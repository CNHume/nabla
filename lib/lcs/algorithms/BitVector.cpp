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
// 2026-12-13 CNHume  Created BitVector implementation
//
#include "lcs/algorithms/BitVector.h"

#include <bit>                          // for countr_zero, popcount

namespace lcs::algorithms {

  BitVector::BitVector(const std::vector<Index>& ones, size_t length)
    : length_(length) {
    //
    // Pack the set bits into 64-bit words.
    //
    words_.assign((length + 63) / 64, 0);
    for (auto p : ones)
      words_[(size_t)p / 64] |= 1ull << ((size_t)p % 64);

    //
    // Two-level rank.  superblockRank_[sb] counts the bits before superblock sb
    // (512 bits each); blockRank_[w] counts, relative to its superblock, the
    // bits of superblock sb before word w (64 bits each).
    //
    const size_t wordCount = words_.size();
    blockRank_.assign(wordCount, 0);
    superblockRank_.assign((wordCount + 7) / 8, 0);
    size_t count = 0;
    for (size_t w = 0; w < wordCount; w++) {
      if (w % 8 == 0)
        superblockRank_[w / 8] = count;
      blockRank_[w] = (uint16_t)(count - superblockRank_[w / 8]);
      count += (size_t)std::popcount(words_[w]);
    }
    ones_ = count;

    //
    // Select directory: selectDir_[i] is the position of the (i * SelectSpan)-th
    // set bit, so select(k) resumes near the answer instead of scanning from 0.
    //
    size_t seen = 0;
    for (size_t w = 0; w < wordCount; w++) {
      uint64_t v = words_[w];
      while (v) {
        if (seen % SelectSpan == 0)
          selectDir_.push_back((Index)(w * 64 + (size_t)std::countr_zero(v)));
        v &= v - 1;                     // clear the lowest set bit
        seen++;
      }
    }
  }

  size_t BitVector::rank(size_t pos) const {
    if (pos >= length_)
      return ones_;                       // popcount of [0, length)
    const size_t w = pos / 64;
    const size_t offset = pos % 64;
    size_t count = (size_t)superblockRank_[pos / 512] + blockRank_[w];
    if (offset)
      count += (size_t)std::popcount(words_[w] & ((1ull << offset) - 1));
    return count;
  }

  size_t BitVector::select(size_t k) const {
    const size_t i = k / SelectSpan;
    const size_t offset = k % SelectSpan;
    //
    // Resume at the (i * SelectSpan)-th set bit, then skip `offset` more.
    //
    size_t word = (size_t)selectDir_[i] / 64;
    size_t bit = (size_t)selectDir_[i] % 64;
    uint64_t w = words_[word] >> bit;   // bits at/after the directory position
    size_t skipped = 0;
    while (true) {
      const size_t ones = (size_t)std::popcount(w);
      if (skipped + ones > offset)
        return word * 64 + bit + SelectInWord(w, offset - skipped);
      skipped += ones;
      word++;
      bit = 0;
      w = words_[word];
    }
  }

  size_t BitVector::SelectInWord(uint64_t word, size_t k) {
    // Byte-wise scan so per-word select is O(8) rather than O(64).
    for (size_t byte = 0; byte < 8; byte++) {
      const uint64_t b = (word >> (byte * 8)) & 0xFF;
      const size_t ones = (size_t)std::popcount(b);
      if (k < ones) {
        uint64_t v = b;
        for (size_t i = 0; i < k; i++)
          v &= v - 1;                   // clear the lowest set bit k times
        return byte * 8 + (size_t)std::countr_zero(v);
      }
      k -= ones;
    }
    return 64;                          // unreachable for a valid k
  }

} // namespace lcs::algorithms
