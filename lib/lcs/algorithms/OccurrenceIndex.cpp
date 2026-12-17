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
// 2026-12-13 CNHume  Created DenseIndex implementation
//
#include "lcs/algorithms/OccurrenceIndex.h"

#include <bit>                          // for bit_width
#include <cstdint>                      // for int64_t
#include <memory>                       // for make_unique

namespace lcs::algorithms {

  const char* OccurrenceIndex::Name(Type type) {
    switch (type) {
    case Type::Automatic: return "Automatic";
    case Type::Dense:     return "Dense";
    case Type::BitVector: return "BitVector";
    case Type::BitPlane:  return "BitPlane";
    }
    return "Unknown";
  }

  template<typename Id>
  DenseIndex::DenseIndex(
    const std::vector<Id>& symbolIds, size_t length, size_t symbols,
    bool needPrev)
    : OccurrenceIndex((Index)length, (Index)symbols, needPrev) {
    //
    // next_[s][p] = first position >= p holding symbol s; length if none.
    // Sized length + 2 so a "first occurrence > p" probe at p == length stays
    // in bounds and returns length (RickTime's sweep relies on the extra slot).
    //
    next_.assign(symbols, std::vector<Index>(length + 2, (Index)length));
    for (int64_t p = (int64_t)length - 1; p >= 0; p--) {
      for (size_t s = 0; s < symbols; s++)
        next_[s][(size_t)p] = next_[s][(size_t)p + 1];
      auto symbol = symbolIds[(size_t)p];
      if (symbol != IdNoIndex<Id>())
        next_[(size_t)symbol][(size_t)p] = (Index)p;
    }

    if (needPrev) {
      //
      // prev_[s][p] = last position <= p holding symbol s; NoIndex if none.
      // A next-only index (needPrev == false) skips this table, halving the
      // dense footprint for forward-only consumers such as RickTime.
      //
      prev_.assign(symbols, std::vector<Index>(length, NoIndex));
      for (size_t p = 0; p < length; p++) {
        for (size_t s = 0; s < symbols; s++)
          prev_[s][p] = p > 0 ? prev_[s][p - 1] : NoIndex;
        auto symbol = symbolIds[p];
        if (symbol != IdNoIndex<Id>())
          prev_[(size_t)symbol][p] = (Index)p;
      }
    }
  }

  template<typename Id>
  BitVectorIndex::BitVectorIndex(
    const std::vector<Id>& symbolIds, size_t length, size_t symbols)
    : OccurrenceIndex((Index)length, (Index)symbols) {
    //
    // Collect each symbol's positions, then pack one BitVector per symbol.
    //
    std::vector<std::vector<Index>> positions(symbols);
    for (size_t p = 0; p < length; p++) {
      auto symbol = symbolIds[p];
      if (symbol != IdNoIndex<Id>())
        positions[(size_t)symbol].push_back((Index)p);
    }
    bit_.reserve(symbols);
    for (size_t s = 0; s < symbols; s++)
      bit_.emplace_back(positions[s], length);
  }

  Index BitVectorIndex::next(Index symbol, Index pos) const {
    const auto& b = bit_[(size_t)symbol];
    // set bits strictly before pos
    const auto r = b.rank((size_t)pos);
    return r < b.ones() ? (Index)b.select(r) : length_;
  }

  Index BitVectorIndex::prev(Index symbol, Index pos) const {
    const auto& b = bit_[(size_t)symbol];
    // set bits at/before pos
    const auto r = b.rank((size_t)pos + 1);
    return r > 0 ? (Index)b.select(r - 1) : NoIndex;
  }

  template<typename Id>
  BitPlaneIndex::BitPlaneIndex(
    const std::vector<Id>& symbolIds, size_t length, size_t symbols)
    : OccurrenceIndex((Index)length, (Index)symbols) {
    //
    // Map NoIndex to a sentinel id == symbols so it occupies a bit-pattern no
    // real symbol claims, then count each symbol.  sigma is the mapped-alphabet
    // size and levels_ = ceil(log2(sigma)) bitplanes.
    //
    std::vector<Index> mapped(length);
    count_.assign(symbols, 0);
    bool hasNoIndex = false;
    for (size_t p = 0; p < length; p++) {
      auto id = symbolIds[p];
      if (id == IdNoIndex<Id>()) {
        hasNoIndex = true;
        mapped[p] = (Index)symbols;
      }
      else {
        mapped[p] = id;
        count_[(size_t)id]++;
      }
    }
    auto sigma = symbols + (hasNoIndex ? 1 : 0);
    levels_ = sigma > 1 ? (size_t)std::bit_width(sigma - 1) : 0;
    if (levels_ == 0)
      return;                           // symbols() <= 1: no planes needed

    //
    // Build the wavelet-matrix bitplanes.  Each level l partitions the current
    // ordering stably by bit (levels_ - 1 - l), MSB first, recording the bit in
    // plane_[l] and the number of zeros in zero_[l].
    //
    zero_.assign(levels_, 0);
    plane_.reserve(levels_);
    std::vector<Index> current = std::move(mapped);
    std::vector<Index> ones;
    std::vector<Index> next(length);
    for (size_t l = 0; l < levels_; l++) {
      auto bit = levels_ - 1 - l;
      size_t zeros = 0;
      for (auto v : current)
        if (!((v >> bit) & 1))
          zeros++;
      zero_[l] = (Index)zeros;
      ones.clear();
      ones.reserve(length - zeros);
      size_t z = 0, o = 0;
      for (size_t p = 0; p < length; p++) {
        if ((current[p] >> bit) & 1) {
          ones.push_back((Index)p);
          next[zeros + o++] = current[p];
        }
        else {
          next[z++] = current[p];
        }
      }
      plane_.emplace_back(ones, length);
      current.swap(next);
    }
  }

  Index BitPlaneIndex::rank(Index symbol, Index pos) const {
    if (symbol >= symbols_)
      return 0;                         // sentinel or invalid, never queried
    if (levels_ == 0)
      return pos;                       // symbols() == 1: every position is 0
    size_t lo = 0, hi = (size_t)pos;    // interval over the top ordering
    for (size_t l = 0; l < levels_; l++) {
      auto bit = levels_ - 1 - l;
      const auto& b = plane_[l];
      if ((symbol >> bit) & 1) {
        lo = (size_t)zero_[l] + b.rank(lo);
        hi = (size_t)zero_[l] + b.rank(hi);
      }
      else {
        lo = lo - b.rank(lo);           // rank0 = pos - rank1
        hi = hi - b.rank(hi);
      }
    }
    return (Index)(hi - lo);
  }

  Index BitPlaneIndex::select(Index symbol, Index k) const {
    if (symbol >= symbols_)
      return length_;                   // sentinel or invalid, never queried
    if (levels_ == 0)
      return k;                         // symbols() == 1: k-th position is k
    //
    // The k-th occurrence is the position just before the first whose rank
    // exceeds k.  rank() is monotonic, so a binary search needs O(log n)
    // rank() calls; a rank-and-select directory over the planes would make
    // this O(k), which can be revisited if the contour scan profiles heavy.
    //
    size_t lo = 0, hi = (size_t)length_;
    while (lo < hi) {
      auto mid = lo + (hi - lo) / 2;
      if (rank(symbol, (Index)mid) <= k)
        lo = mid + 1;
      else
        hi = mid;
    }
    return (Index)(lo - 1);
  }

  Index BitPlaneIndex::next(Index symbol, Index pos) const {
    if (symbol >= symbols_)
      return length_;
    if (levels_ == 0)
      return pos < length_ ? pos : length_;
    auto r = rank(symbol, pos);
    return r < count_[(size_t)symbol] ? select(symbol, r) : length_;
  }

  Index BitPlaneIndex::prev(Index symbol, Index pos) const {
    if (symbol >= symbols_)
      return NoIndex;
    if (levels_ == 0) {
      auto index = pos < length_ ?
        pos : (length_ > 0 ? length_ - 1 : NoIndex);
      return index;
    }
    auto r = rank(symbol, pos + 1);
    return r > 0 ? select(symbol, r - 1) : NoIndex;
  }

  namespace {
    //
    // Resident bytes of one BitVector over `length` positions: the packed
    // 64-bit words plus the two-level rank directory and the select directory
    // (bounded above by one entry per 512 positions).
    //
    size_t BitVectorFootprint(size_t length) {
      const auto words = (length + 63) / 64;
      return words * sizeof(uint64_t)           // words_
        + (words + 7) / 8 * sizeof(uint64_t)    // superblockRank_
        + words * sizeof(uint16_t)              // blockRank_
        + (length / 512 + 1) * sizeof(Index);   // selectDir_ upper bound
    }
  }

  template<typename Id>
  std::unique_ptr<OccurrenceIndex> MakeOccurrenceIndex(
    const std::vector<Id>& symbolIds, size_t length, size_t symbols,
    OccurrenceIndex::Type type, bool needPrev) {
    //
    // Automatic resolves to the fastest representation that fits the budget.
    //
    auto selected = type;
    if (selected == OccurrenceIndex::Type::Automatic) {
      //
      // Fastest that fits a 1 GB budget: dense while the materialized answers
      // fit; otherwise the per-symbol bitvectors; otherwise the k bitplanes,
      // whose k*length/8 footprint is the only form that survives large inputs
      // over large alphabets (where symbols*length/8 itself exceeds budget).
      //
      //[ToDo] Assess query performance before raising the BitVector budget:
      // the tiers currently share the dense 1 GB threshold, which may demote
      // the O(1) bitvectors to the slower bitplanes sooner than available RAM
      // would require.
      //
      constexpr uint64_t budget = 1ull << 30;   // 1 GB
      const uint64_t denseBytes = (needPrev ? 2 : 1)
        * sizeof(Index) * (uint64_t)symbols * ((uint64_t)length + 1);
      if (denseBytes <= budget)
        selected = OccurrenceIndex::Type::Dense;
      else if ((uint64_t)symbols * BitVectorFootprint(length) <= budget)
        selected = OccurrenceIndex::Type::BitVector;
      else
        selected = OccurrenceIndex::Type::BitPlane;
    }
    switch (selected) {
    case OccurrenceIndex::Type::Dense:
      return std::make_unique<DenseIndex>(symbolIds, length, symbols, needPrev);
    case OccurrenceIndex::Type::BitVector:
      return std::make_unique<BitVectorIndex>(symbolIds, length, symbols);
    case OccurrenceIndex::Type::BitPlane:
      return std::make_unique<BitPlaneIndex>(symbolIds, length, symbols);
    default:
      return nullptr;                   // unreachable
    }
  }

  //
  // Explicit instantiations for the two symbol-id widths: the narrow uint8_t
  // ids used for small alphabets and the Index-width ids used otherwise.
  //
  template DenseIndex::DenseIndex(const std::vector<uint8_t>&, size_t, size_t, bool);
  template DenseIndex::DenseIndex(const std::vector<Index>&, size_t, size_t, bool);
  template BitVectorIndex::BitVectorIndex(const std::vector<uint8_t>&, size_t, size_t);
  template BitVectorIndex::BitVectorIndex(const std::vector<Index>&, size_t, size_t);
  template BitPlaneIndex::BitPlaneIndex(const std::vector<uint8_t>&, size_t, size_t);
  template BitPlaneIndex::BitPlaneIndex(const std::vector<Index>&, size_t, size_t);
  template std::unique_ptr<OccurrenceIndex> MakeOccurrenceIndex<uint8_t>(
    const std::vector<uint8_t>&, size_t, size_t, OccurrenceIndex::Type, bool);
  template std::unique_ptr<OccurrenceIndex> MakeOccurrenceIndex<Index>(
    const std::vector<Index>&, size_t, size_t, OccurrenceIndex::Type, bool);

} // namespace lcs::algorithms
