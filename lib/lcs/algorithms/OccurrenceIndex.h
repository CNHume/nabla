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
// 2026-12-13 CNHume  Created OccurrenceIndex class
//
// An OccurrenceIndex answers next/previous occurrence queries over one string
// whose symbols are compressed to dense ids.  It is the O(ns) preprocessing
// behind the Rick contour scans.
//
// Before this abstraction RickSpace materialized one dense answer table (an
// Index per symbol-position pair, O(symbols x length) memory), which exhausted
// RAM on genome-scale inputs.  It now selects among three interchangeable
// representations by footprint:
//
//   Dense      the dense answer table; fastest, while it fits the budget
//   BitVector  one packed rank/select bit vector per symbol (~symbols x length
//              bits), for large inputs over small alphabets
//   BitPlane   k = ceil(log2 symbols) bitplanes (~k x length bits), for large
//              inputs over large alphabets
//
// MakeOccurrenceIndex chooses automatically, so a large input no longer runs
// out of memory: it degrades to BitVector or BitPlane instead, trading query
// speed for footprint only as needed.  This is what lets the 64-bit build
// process inputs longer than 4G positions.
//
#pragma once

#include "lcs/Types.h"
#include "lcs/algorithms/BitVector.h"

#include <cstddef>                      // for size_t
#include <limits>                       // for numeric_limits
#include <memory>                       // for unique_ptr
#include <vector>                       // for vector

namespace lcs::algorithms {

  //
  // NoIndex sentinel for an id type: the type's maximum value.  The dense
  // symbol ids are widened to Index only when handed to an OccurrenceIndex
  // query, so a narrow id type (uint8_t) uses 0xFF as its sentinel instead of
  // the Index-width NoIndex.
  //
  template<typename Id>
  constexpr Id IdNoIndex() { return std::numeric_limits<Id>::max(); }

  //
  // Answers, per symbol id, the first (or last) position at/after (or at/before)
  // a bound.  `symbol` is a dense id in [0, symbols()) and `pos` a position in
  // the indexed string.
  //
  class OccurrenceIndex {
  public:
    enum class Type { Automatic, Dense, BitVector, BitPlane };
    // Printable name of a representation, for the verbose selection message.
    static const char* Name(Type type);
    OccurrenceIndex(Index length, Index symbols, bool needPrev = true)
      : length_(length), symbols_(symbols), needPrev_(needPrev) {}
    virtual ~OccurrenceIndex() = default;
    // First position >= pos holding `symbol`; length() if none.
    virtual Index next(Index symbol, Index pos) const = 0;
    // Last position <= pos holding `symbol`; NoIndex if none.  Only valid when
    // needPrev() is true; a next-only index leaves it unanswered.
    virtual Index prev(Index symbol, Index pos) const = 0;
    // Concrete representation, for diagnostics.
    virtual Type type() const = 0;
    Index length() const { return length_; }
    Index symbols() const { return symbols_; }
    bool needPrev() const { return needPrev_; }
  protected:
    Index length_, symbols_;
    bool needPrev_;
  };

  //
  // DenseIndex materializes every answer in next_/prev_ arrays.
  // Today's occurrence table: one 32/64-bit Index per (symbol, position).
  //
  class DenseIndex : public OccurrenceIndex {
  public:
    template<typename Id>
    DenseIndex(const std::vector<Id>& symbolIds, size_t length, size_t symbols,
      bool needPrev = true);
    Index next(Index symbol, Index pos) const override {
      return next_[(size_t)symbol][(size_t)pos];
    }
    Index prev(Index symbol, Index pos) const override {
      return prev_[(size_t)symbol][(size_t)pos];
    }
    Type type() const override { return Type::Dense; }
  private:
    std::vector<std::vector<Index>> next_, prev_;
  };

  //
  // BitVectorIndex stores one BitVector per symbol and derives next/prev from
  // rank/select: next = select(rank(pos) + 1), prev = select(rank(pos + 1) - 1).
  //
  class BitVectorIndex : public OccurrenceIndex {
  public:
    template<typename Id>
    BitVectorIndex(const std::vector<Id>& symbolIds, size_t length, size_t symbols);
    Index next(Index symbol, Index pos) const override;
    Index prev(Index symbol, Index pos) const override;
    Type type() const override { return Type::BitVector; }
  private:
    std::vector<BitVector> bit_;
  };

  //
  // BitPlaneIndex stores the symbol-id sequence as k = ceil(log2(symbols))
  // bitplanes — one BitVector per bit, wavelet-matrix style — and derives
  // next/prev from rank/select navigation over those planes.
  //
  class BitPlaneIndex : public OccurrenceIndex {
  public:
    template<typename Id>
    BitPlaneIndex(const std::vector<Id>& symbolIds, size_t length, size_t symbols);
    Index next(Index symbol, Index pos) const override;
    Index prev(Index symbol, Index pos) const override;
    Type type() const override { return Type::BitPlane; }
  private:
    Index rank(Index symbol, Index pos) const;  // count of symbol in [0, pos)
    Index select(Index symbol, Index k) const;  // position of the k-th occurrence
    size_t levels_;                             // bitplane count
    std::vector<BitVector> plane_;              // plane_[l] = bits of level l
    std::vector<Index> zero_;                   // zeros per level
    std::vector<Index> count_;                  // occurrences per symbol
  };

  //
  // Factory: builds the requested representation.  Automatic picks the fastest
  // that fits a memory budget — Dense, then BitVector, then BitPlane for the
  // large-input, large-alphabet regime.
  //
  template<typename Id>
  std::unique_ptr<OccurrenceIndex> MakeOccurrenceIndex(
    const std::vector<Id>& symbolIds, size_t length, size_t symbols,
    OccurrenceIndex::Type type = OccurrenceIndex::Type::Automatic,
    bool needPrev = true);

} // namespace lcs::algorithms
