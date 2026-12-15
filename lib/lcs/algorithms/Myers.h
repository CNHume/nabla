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
// 2026-10-27 CNHume  Created Myers class
//
// Myers (1986) minimal edit-script algorithm, run over code points (text) or
// records (lines/words).  The shortest edit script (insertions + deletions) is
// the dual of the LCS: the diagonal "snake" runs are exactly the matched
// positions.  It is the near-identical fast path, guarded by a memory-derived
// D budget.
//
// Based on:
//   Eugene W. Myers, "An O(ND) Difference Algorithm and Its Variations",
//   Algorithmica 1 (1986), pp. 251-266.
//
#pragma once

#include "lcs/LCS.h"                    // for LCS base, Pair
#include "lcs/files/CodePoints.h"
#include "lcs/metrics/Statistics.h"     // for metrics::Statistics

#include <cstdint>                      // for int64_t
#include <memory>                       // for shared_ptr
#include <string>                       // for string
#include <vector>                       // for vector

namespace lcs::algorithms {

  class Myers {
  public:
    //
    // Compute the LCS length and, when pairs is non-null, the matched positions
    // as a linked list of (begin1, begin2) Pairs in ascending order.
    //
    //[Note]Myers is symmetric in its two strings, so no |s1| <= |s2| swap is
    // required.  It throws when the edit distance exceeds the memory-derived
    // budget rather than spending O(N*D) time on a dissimilar input.
    //
    static Length Find(
      std::shared_ptr<Pair>* pairs, metrics::Statistics* statistics,
      const files::CodePoints& s1, const files::CodePoints& s2);
    //
    // Record path: compare sequences of records.  Records must already be
    // normalized for case/space; indices map 1:1 to the input records.
    //
    static Length Find(
      std::shared_ptr<Pair>* pairs, metrics::Statistics* statistics,
      const std::vector<std::string>& r1, const std::vector<std::string>& r2);
    //
    // Length-only probe: run the forward D-path sweep up to `budget`, keeping
    // only the previous frontier (O(budget) memory), and return the edit
    // distance D, or -1 when D exceeds the budget.  The -Aa dispatch uses this
    // to test whether Myers is in its fast range before committing to its
    // O(D^2) reconstruction history.
    //
    static std::int64_t ProbeDistance(
      const files::CodePoints& s1, const files::CodePoints& s2,
      std::int64_t budget);
    static std::int64_t ProbeDistance(
      const std::vector<std::string>& r1, const std::vector<std::string>& r2,
      std::int64_t budget);
    //
    // The length from a known edit distance, without re-running the O(D^2)
    // sweep.  The -Aa dispatch calls this for the length-only find once its
    // probe has already determined D, so the sweep is not done twice.
    //
    static Length FindLength(
      metrics::Statistics* statistics, Length m, Length n, std::int64_t distance);
  };

} // namespace lcs::algorithms
