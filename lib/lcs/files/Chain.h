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
// 2026-12-18 CNHume  Created Chain class
//
// Chain parses UCSC chain-format alignment skeletons:
//
//   https://genome.ucsc.edu/goldenPath/help/chain.html
//
// A chain is a run of ungapped aligned blocks separated by gaps (indels).
// Each block is "size" aligned base pairs; the "dt" (target) and "dq"
// (query) fields are the gaps between consecutive blocks.  The header names
// the target (t, the reference) and query (q) sequences and their extents.
//
#pragma once

#include <cstdint>                      // for uint64_t
#include <memory>                       // for shared_ptr
#include <string>                       // for string
#include <vector>                       // for vector

namespace lcs {
  class Delta;                          // forward declaration for Restore()
}

namespace lcs::files {

  //
  // One ungapped aligned block and the gaps that follow it.  The terminal
  // block of a chain carries dt = dq = 0.
  //
  struct ChainBlock {
    std::uint64_t size = 0;             // aligned base pairs (both sequences)
    std::uint64_t dt = 0;               // target gap to the next block
    std::uint64_t dq = 0;               // query gap to the next block
  };

  //
  // One chain: a target/query alignment skeleton.
  //
  struct Chain {
    //
    // A half-open coordinate range [start, end).
    //
    struct Span {
      std::uint64_t start = 0;
      std::uint64_t end = 0;
    };

    //
    // A walked chain segment: an aligned block (exact match) or a divergent
    // gap, each with its global reference and query extents.  A block has
    // refEnd - refStart == queryEnd - queryStart == size.
    //
    struct Segment {
      bool isBlock = false;
      std::uint64_t refStart = 0;
      std::uint64_t refEnd = 0;
      std::uint64_t queryStart = 0;
      std::uint64_t queryEnd = 0;
    };

    //
    // The regions of the reference and query that no chain covers.
    //
    struct Uncovered {
      std::vector<Span> reference;
      std::vector<Span> query;
    };

    std::uint64_t score = 0;
    std::string tName;                  // target name (reference)
    std::uint64_t tSize = 0;
    char tStrand = '+';
    std::uint64_t tStart = 0;
    std::uint64_t tEnd = 0;
    std::string qName;                  // query name
    std::uint64_t qSize = 0;
    char qStrand = '+';
    std::uint64_t qStart = 0;
    std::uint64_t qEnd = 0;
    std::uint64_t id = 0;
    std::vector<ChainBlock> blocks;

    //
    // Walk the chain in order, yielding its blocks and gaps, each with its
    // global reference and query coordinates.  This is the geometry that
    // ChainAndCompare consumes.
    //
    std::vector<Segment> Segments() const;

    //
    // The divergent gaps only (Segments() filtered to !isBlock).
    //
    std::vector<Segment> Gaps() const;

    //
    // Shift a gap's locally-computed intervals back to the full-input
    // coordinates.  `segment` must be a gap Segment of this chain; the
    // intervals are 0-based within [segment.refStart, segment.refEnd) x
    // [segment.queryStart, segment.queryEnd).
    //
    void Restore(const Segment& segment, std::shared_ptr<Delta>& intervals) const;

    //
    // The reference/query runs that no chain covers, in ascending order.
    //
    static Uncovered UncoveredRegions(
      const std::vector<Chain>& chains,
      std::uint64_t referenceSize, std::uint64_t querySize);
  };

  //
  // ChainFile parses a UCSC chain-format file.  Parse() expects the file's
  // lines (one per record, as read by Record::Read with isword = false) and
  // throws std::runtime_error, naming the offending line number, on any
  // malformed input.
  //
  class ChainFile {
  public:
    static std::vector<Chain> Parse(const std::vector<std::string>& lines);
  };

} // namespace lcs::files
