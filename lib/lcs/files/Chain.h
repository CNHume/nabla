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
#include <string>                       // for string
#include <vector>                       // for vector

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
