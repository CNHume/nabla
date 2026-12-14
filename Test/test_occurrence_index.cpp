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
// 2026-12-13 CNHume  Created occurrence-index tests
//
#include "doctest/doctest.h"
#include "lcs/algorithms/BitVector.h"
#include "lcs/algorithms/OccurrenceIndex.h"

#include <algorithm>                    // for lower_bound
#include <cstddef>                      // for size_t
#include <random>                       // for mt19937
#include <string>                       // for string
#include <vector>

using namespace std;
using namespace lcs;
using algorithms::BitPlaneIndex;
using algorithms::BitVector;
using algorithms::BitVectorIndex;
using algorithms::DenseIndex;
using algorithms::MakeOccurrenceIndex;
using algorithms::OccurrenceIndex;

namespace {

  // Naive rank: count of set bits in [0, pos).
  size_t naiveRank(const vector<Index>& positions, size_t pos) {
    return (size_t)(lower_bound(positions.begin(), positions.end(), (Index)pos)
      - positions.begin());
  }

  // A sorted list of distinct positions: keep a bit with the given percentage.
  vector<Index> randomPositions(mt19937& rng, size_t length, int densityPct) {
    vector<Index> positions;
    for (size_t p = 0; p < length; p++)
      if ((int)(rng() % 100) < densityPct)
        positions.push_back((Index)p);
    return positions;
  }

  // A symbol-id sequence, with an occasional NoIndex (symbol never in the other
  // string), covering alphabet sizes that straddle the log2 boundaries.
  vector<Index> randomSymbolIds(mt19937& rng, size_t length, size_t symbols) {
    vector<Index> ids(length);
    for (size_t p = 0; p < length; p++)
      ids[p] = (rng() % (symbols + 4) == 0) ?
        NoIndex : (Index)(rng() % symbols);
    return ids;
  }

} // namespace

TEST_CASE("BitVector rank and select match a naive scan") {
  mt19937 rng(20261213u);
  for (int iter = 0; iter < 400; ++iter) {
    auto length = (size_t)(rng() % 300);
    auto positions = randomPositions(rng, length, (int)(rng() % 101));
    BitVector bv(positions, length);

    REQUIRE(bv.ones() == positions.size());

    // rank over every position, including the length sentinel.
    for (size_t pos = 0; pos <= length; pos++)
      CHECK(bv.rank(pos) == naiveRank(positions, pos));

    // select over every set bit.
    for (size_t k = 0; k < positions.size(); k++)
      CHECK(bv.select(k) == (size_t)positions[k]);
  }
}

TEST_CASE("BitVector edge cases") {
  // Empty.
  {
    BitVector bv({}, 0);
    CHECK(bv.ones() == 0);
    CHECK(bv.rank(0) == 0);
  }
  // All ones.
  {
    size_t n = 300;
    vector<Index> ones(n);
    for (size_t i = 0; i < n; i++) ones[i] = (Index)i;
    BitVector bv(ones, n);
    for (size_t pos = 0; pos <= n; pos++)
      CHECK(bv.rank(pos) == pos);
    for (size_t k = 0; k < n; k++)
      CHECK(bv.select(k) == k);
  }
  // A single set bit at each boundary.
  for (size_t n : { (size_t)1, (size_t)2, (size_t)64, (size_t)65, (size_t)300 }) {
    for (size_t bit : { (size_t)0, n - 1 }) {
      BitVector bv({ (Index)bit }, n);
      CHECK(bv.ones() == 1);
      CHECK(bv.rank(bit) == 0);
      CHECK(bv.rank(bit + 1) == 1);
      CHECK(bv.select(0) == bit);
    }
  }
}

TEST_CASE("OccurrenceIndex factory and names") {
  CHECK(string(OccurrenceIndex::Name(OccurrenceIndex::Type::Automatic)) == "Automatic");
  CHECK(string(OccurrenceIndex::Name(OccurrenceIndex::Type::Dense)) == "Dense");
  CHECK(string(OccurrenceIndex::Name(OccurrenceIndex::Type::BitVector)) == "BitVector");
  CHECK(string(OccurrenceIndex::Name(OccurrenceIndex::Type::BitPlane)) == "BitPlane");

  // The explicit representations agree over the same symbol-id sequence.
  vector<Index> symbolIds = { 0, 1, NoIndex, 0, 2, 1, 0, 2, 2, 1 };
  auto dense = MakeOccurrenceIndex(symbolIds, symbolIds.size(), 3, OccurrenceIndex::Type::Dense);
  auto bits = MakeOccurrenceIndex(symbolIds, symbolIds.size(), 3, OccurrenceIndex::Type::BitVector);
  for (size_t symbol = 0; symbol < 3; symbol++)
    for (size_t pos = 0; pos <= symbolIds.size(); pos++)
      CHECK(bits->next((Index)symbol, (Index)pos) == dense->next((Index)symbol, (Index)pos));
  for (size_t symbol = 0; symbol < 3; symbol++)
    for (size_t pos = 0; pos < symbolIds.size(); pos++)
      CHECK(bits->prev((Index)symbol, (Index)pos) == dense->prev((Index)symbol, (Index)pos));

  // BitPlane agrees as well.
  auto plane = MakeOccurrenceIndex(symbolIds, symbolIds.size(), 3, OccurrenceIndex::Type::BitPlane);
  for (size_t symbol = 0; symbol < 3; symbol++)
    for (size_t pos = 0; pos <= symbolIds.size(); pos++)
      CHECK(plane->next((Index)symbol, (Index)pos) == dense->next((Index)symbol, (Index)pos));
  for (size_t symbol = 0; symbol < 3; symbol++)
    for (size_t pos = 0; pos < symbolIds.size(); pos++)
      CHECK(plane->prev((Index)symbol, (Index)pos) == dense->prev((Index)symbol, (Index)pos));
}

TEST_CASE("Automatic selects Dense for small inputs and BitPlane for large") {
  // Small: the dense answers fit the budget.
  {
    vector<Index> symbolIds = { 0, 1, 0, 1 };
    auto index = MakeOccurrenceIndex(symbolIds, 4, 2, OccurrenceIndex::Type::Automatic);
    CHECK(dynamic_cast<DenseIndex*>(index.get()) != nullptr);
  }
  // Large input x large alphabet: the per-symbol bitvectors would exceed the
  // budget, so Automatic falls back to the k = ceil(log2(symbols)) bitplanes.
  {
    const size_t symbols = 100000, length = 100000;
    vector<Index> symbolIds(length);
    mt19937 rng(20261213u);
    for (auto& id : symbolIds)
      id = (Index)(rng() % symbols);
    auto index = MakeOccurrenceIndex(symbolIds, length, symbols, OccurrenceIndex::Type::Automatic);
    REQUIRE(dynamic_cast<BitPlaneIndex*>(index.get()) != nullptr);

    // Spot-check one symbol against a naive scan.
    auto symbol = symbolIds[length - 1];
    CHECK(index->prev(symbol, (Index)(length - 1)) == (Index)(length - 1));
    size_t expected = 0;
    while (expected < length && symbolIds[expected] != symbol)
      expected++;
    CHECK(index->next(symbol, 0) == (Index)expected);
  }
}

TEST_CASE("BitVectorIndex agrees with DenseIndex") {
  mt19937 rng(20261213u);
  const size_t alphabets[] = { 1, 2, 4, 5, 7, 8, 9, 15, 16, 17, 25, 64, 256 };
  for (auto symbols : alphabets) {
    for (int iter = 0; iter < 40; ++iter) {
      auto length = (size_t)(rng() % 300);
      auto symbolIds = randomSymbolIds(rng, length, symbols);

      DenseIndex dense(symbolIds, length, symbols);
      BitVectorIndex bits(symbolIds, length, symbols);

      for (size_t symbol = 0; symbol < symbols; symbol++) {
        // next over [0, length] (length is the "none" sentinel).
        for (size_t pos = 0; pos <= length; pos++)
          CHECK(bits.next((Index)symbol, (Index)pos) ==
                dense.next((Index)symbol, (Index)pos));
        // prev over [0, length).
        for (size_t pos = 0; pos < length; pos++)
          CHECK(bits.prev((Index)symbol, (Index)pos) ==
                dense.prev((Index)symbol, (Index)pos));
      }
    }
  }
}

TEST_CASE("BitPlaneIndex agrees with DenseIndex") {
  mt19937 rng(20261213u);
  const size_t alphabets[] = { 1, 2, 4, 5, 7, 8, 9, 15, 16, 17, 25, 64, 256 };
  for (auto symbols : alphabets) {
    for (int iter = 0; iter < 8; ++iter) {
      auto length = (size_t)(rng() % 200);
      auto symbolIds = randomSymbolIds(rng, length, symbols);

      DenseIndex dense(symbolIds, length, symbols);
      BitPlaneIndex plane(symbolIds, length, symbols);

      for (size_t symbol = 0; symbol < symbols; symbol++) {
        for (size_t pos = 0; pos <= length; pos++)
          CHECK(plane.next((Index)symbol, (Index)pos) ==
                dense.next((Index)symbol, (Index)pos));
        for (size_t pos = 0; pos < length; pos++)
          CHECK(plane.prev((Index)symbol, (Index)pos) ==
                dense.prev((Index)symbol, (Index)pos));
      }
    }
  }

  // Empty index never matches.
  {
    BitPlaneIndex plane(std::vector<Index>{}, 0, 0);
    CHECK(plane.next(0, 0) == 0);
    CHECK(plane.prev(0, 0) == NoIndex);
  }
  // Single-symbol alphabet (no bitplanes): every position is symbol 0.
  {
    BitPlaneIndex plane(std::vector<Index>{ 0, 0, 0 }, 3, 1);
    CHECK(plane.next(0, 0) == 0);
    CHECK(plane.next(0, 2) == 2);
    CHECK(plane.next(0, 3) == 3);
    CHECK(plane.prev(0, 2) == 2);
    CHECK(plane.prev(0, 3) == 2);
  }
  // All-NoIndex positions never match a real symbol.
  {
    BitPlaneIndex plane(std::vector<Index>{ NoIndex, NoIndex }, 2, 1);
    CHECK(plane.next(0, 0) == 2);
    CHECK(plane.prev(0, 0) == NoIndex);
  }
}
