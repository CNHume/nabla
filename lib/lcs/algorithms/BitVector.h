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
// 2026-12-13 CNHume  Created BitVector class
//
// A BitVector is a packed bit array with O(1) rank and select, the two queries
// behind the compact occurrence-index representations.
//
#pragma once

#include "lcs/Types.h"

#include <cstddef>                      // for size_t
#include <cstdint>                      // for uint16_t, uint64_t
#include <vector>                       // for vector

namespace lcs::algorithms {

  class BitVector {
  public:
    // Build from the sorted positions of the set bits (may be empty).
    BitVector(const std::vector<Index>& ones, size_t length);
    size_t length() const { return length_; }
    size_t ones() const { return ones_; }
    // Popcount of the bits in [0, pos).
    size_t rank(size_t pos) const;
    // Position of the (k + 1)-th set bit; k must be < ones().
    size_t select(size_t k) const;
  private:
    static constexpr size_t SelectSpan = 512;  // set bits per directory entry
    static size_t SelectInWord(uint64_t word, size_t k);  // k-th set bit (0-based)
    size_t length_, ones_;
    std::vector<uint64_t> words_;          // packed bits
    std::vector<uint64_t> superblockRank_; // popcount per 512-bit superblock
    std::vector<uint16_t> blockRank_;      // popcount per 64-bit block, relative
    std::vector<Index> selectDir_;         // position of every 512-th set bit
  };

} // namespace lcs::algorithms
