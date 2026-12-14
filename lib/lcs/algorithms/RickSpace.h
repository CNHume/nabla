// Copyright (C) 2017-2026, Christopher N. Hume.  All rights reserved.
//
// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 3 of the License, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with this library; if not, see <https://www.gnu.org/licenses/>.
//
// 2026-10-09 CNHume  Created RickSpace class
//
// Rick (2000) linear-space LCS.  The contour scans query O(1) next/previous
// occurrence tables ("LeftPos"/"TopPos" preprocessing) built either directly
// from code-point strings (the character path) or from the shared
// Hunt-Szymanski match lists (the record path).
//
// Based on:
//   Claus Rick, "Simple and fast linear space computation of longest common
//   subsequences", Information Processing Letters 75 (2000), pp. 275-281.
//
#pragma once

#include "lcs/LCS.h"                    // for MATCHES, Pair
#include "lcs/Types.h"                  // for Index, NoIndex
#include "lcs/files/CodePoints.h"
#include "lcs/metrics/Progress.h"       // for metrics::Progress
#include "lcs/metrics/Statistics.h"     // for metrics::Statistics

#include <cstddef>                      // for size_t
#include <cstdint>                      // for int64_t, uint64_t
#include <memory>                       // for shared_ptr, unique_ptr
#include <string>                       // for u32string
#include <vector>                       // for vector

namespace lcs::algorithms {

  class OccurrenceIndex;

  class RickSpace {
  public:
    //
    // isverbose and the diagnostic counters are instance state: one RickSpace
    // object reports one comparison, so runs never share globals.
    //
    explicit RickSpace(bool isverbose = false) : isverbose(isverbose) {}

    //
    // Find the LCS length and matched positions.  When non-null, *pairs is a
    // linked list of matched (begin1, begin2) positions in ascending order.
    //
    // The match-list overload serves the record path; the code-point overload
    // builds O(ns) tables directly from the strings and serves the character
    // path.  Both assume size1 <= size2.
    //
    Length Find(
      std::shared_ptr<Pair>* pairs, metrics::Statistics* statistics,
      metrics::Progress* progress,
      const MATCHES& matches,
      Length size1, Length size2);
    Length Find(
      std::shared_ptr<Pair>* pairs, metrics::Statistics* statistics,
      metrics::Progress* progress,
      const files::CodePoints& s1, const files::CodePoints& s2);

    //
    // Diagnostic counters (since the last ResetCounters()): the number of
    // dominant matches generated (Candidates), the number of diagonal sweep
    // steps (Rows), and the number of contour sweeps run (Contours).  They
    // witness the narrowing of the contour scans toward the O(p(n-p)) bound.
    //
    std::uint64_t Candidates = 0;
    std::uint64_t Rows = 0;
    std::uint64_t Contours = 0;
    bool isverbose;
    void ResetCounters();

  private:
    struct Match {
      Index row = 0;
      Index column = 0;
    };

    struct Result {
      bool hasMidpoint = false;
      Length length = 0;                // LCS length of the sub-problem
      Match midpoint;
    };

    // A contour is an antichain of dominant matches sorted by ascending row,
    // which forces descending column.
    using Contour = std::vector<Match>;

    //
    // O(1) next/previous occurrence tables over both strings.  rowId[row] is
    // the symbol id of s1[row] and colId[column] that of s2[column] (IdNoIndex
    // when the symbol never occurs); index1/index2 answer the next/previous
    // occurrence queries over s1/s2.  Id is the symbol-id width: uint8_t for
    // small alphabets, Index otherwise.
    //
    template<typename Id>
    struct OccurrenceTable {
      std::vector<Id> rowId;            // symbol id of each s1 position
      std::vector<Id> colId;            // symbol id of each s2 position
      std::unique_ptr<OccurrenceIndex> index1;  // next/prev over s1 (rows)
      std::unique_ptr<OccurrenceIndex> index2;  // next/prev over s2 (columns)
      int64_t rows = 0;                 // size1
      int64_t columns = 0;              // size2
      int64_t symbols = 0;              // distinct symbols
      mutable uint64_t contourBound = 0;// estimated contour sweeps, for progress
    };

    template<typename Id>
    void ReportIndex(const OccurrenceTable<Id>& occ);
    template<typename Id>
    Length Solve(std::shared_ptr<Pair>* pairs, const OccurrenceTable<Id>& occ,
      size_t size1, size_t size2, metrics::Progress* progress);
    OccurrenceTable<Index> BuildOccurrenceTable(const MATCHES& matches, size_t size1, size_t size2);
    template<typename Id>
    OccurrenceTable<Id> BuildOccurrenceTable(const files::CodePoints& s1, const files::CodePoints& s2);
    template<typename Id>
    void Trim(const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1,
      size_t& prefix, size_t& suffix);
    template<typename Id>
    void Hirschberg(const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1,
      std::vector<Match>& out, metrics::Progress* progress);
    template<typename Id>
    void HirschbergCore(const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1,
      std::vector<Match>& out, metrics::Progress* progress);
    template<typename Id>
    Result FindMidpoint(const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1,
      metrics::Progress* progress);
    Contour CutForward(const Contour& forward, const Contour& backward);
    Contour CutBackward(const Contour& backward, const Contour& forward);
    template<typename Id>
    Contour FirstForward(const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1);
    template<typename Id>
    Contour NextForward(const Contour& contour, const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1);
    template<typename Id>
    Contour FirstBackward(const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1);
    template<typename Id>
    Contour NextBackward(const Contour& contour, const OccurrenceTable<Id>& occ,
      size_t row0, size_t row1, size_t column0, size_t column1);
    bool Crossed(const Contour& forward, const Contour& backward);
    Match Midpoint(const Contour& forward, const Contour& backward);
    template<typename Id>
    void SetContourBound(OccurrenceTable<Id>& occ, uint64_t pMax);
  };

} // namespace lcs::algorithms
