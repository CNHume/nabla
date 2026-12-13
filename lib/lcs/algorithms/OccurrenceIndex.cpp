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

#include <cstdint>                      // for int64_t
#include <format>                       // for format
#include <iostream>                     // for cerr
#include <memory>                       // for make_unique
#include <stdexcept>                    // for runtime_error

namespace lcs::algorithms {

  bool OccurrenceIndex::isverbose = false;

  const char* OccurrenceIndex::Name(Type type) {
    switch (type) {
    case Type::Automatic: return "Automatic";
    case Type::Dense:     return "Dense";
    case Type::BitVector: return "BitVector";
    case Type::BitPlane:  return "BitPlane";
    }
    return "Unknown";
  }

  DenseIndex::DenseIndex(
    const std::vector<Index>& symbolIds, size_t length, size_t symbols)
    : OccurrenceIndex((Index)length, (Index)symbols) {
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
      if (symbol != NoIndex)
        next_[(size_t)symbol][(size_t)p] = (Index)p;
    }

    //
    // prev_[s][p] = last position <= p holding symbol s; NoIndex if none.
    //
    prev_.assign(symbols, std::vector<Index>(length, NoIndex));
    for (size_t p = 0; p < length; p++) {
      for (size_t s = 0; s < symbols; s++)
        prev_[s][p] = p > 0 ? prev_[s][p - 1] : NoIndex;
      auto symbol = symbolIds[p];
      if (symbol != NoIndex)
        prev_[(size_t)symbol][p] = (Index)p;
    }
  }

  BitVectorIndex::BitVectorIndex(
    const std::vector<Index>& symbolIds, size_t length, size_t symbols)
    : OccurrenceIndex((Index)length, (Index)symbols) {
    //
    // Collect each symbol's positions, then pack one BitVector per symbol.
    //
    std::vector<std::vector<Index>> positions(symbols);
    for (size_t p = 0; p < length; p++) {
      auto symbol = symbolIds[p];
      if (symbol != NoIndex)
        positions[(size_t)symbol].push_back((Index)p);
    }
    bit_.reserve(symbols);
    for (size_t s = 0; s < symbols; s++)
      bit_.emplace_back(positions[s], length);
  }

  Index BitVectorIndex::next(Index symbol, Index pos) const {
    const auto& b = bit_[(size_t)symbol];
    const auto r = b.rank((size_t)pos);        // set bits strictly before pos
    return r < b.ones() ? (Index)b.select(r) : length_;
  }

  Index BitVectorIndex::prev(Index symbol, Index pos) const {
    const auto& b = bit_[(size_t)symbol];
    const auto r = b.rank((size_t)pos + 1);    // set bits at/ before pos
    return r > 0 ? (Index)b.select(r - 1) : NoIndex;
  }

  std::unique_ptr<OccurrenceIndex> MakeOccurrenceIndex(
    const std::vector<Index>& symbolIds, size_t length, size_t symbols,
    OccurrenceIndex::Type type) {
    //
    // Automatic resolves to the fastest representation that fits the budget,
    // then report the choice under verbose.
    //
    auto selected = type;
    if (selected == OccurrenceIndex::Type::Automatic) {
      constexpr uint64_t denseBudget = 1ull << 30;    // 1 GB
      const uint64_t denseBytes =
        2 * sizeof(Index) * (uint64_t)symbols * ((uint64_t)length + 1);
      selected = denseBytes <= denseBudget ?
        OccurrenceIndex::Type::Dense : OccurrenceIndex::Type::BitVector;
    }
    if (OccurrenceIndex::isverbose)
      std::cerr << std::format("Selected {} occurrence index over {} positions\n",
        OccurrenceIndex::Name(selected), length);
    switch (selected) {
    case OccurrenceIndex::Type::Dense:
      return std::make_unique<DenseIndex>(symbolIds, length, symbols);
    case OccurrenceIndex::Type::BitVector:
      return std::make_unique<BitVectorIndex>(symbolIds, length, symbols);
    case OccurrenceIndex::Type::BitPlane:
      throw std::runtime_error("BitPlane representation is not yet implemented");
    default:
      return nullptr;                     // unreachable
    }
  }

} // namespace lcs::algorithms
