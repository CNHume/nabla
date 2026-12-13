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

namespace lcs::algorithms {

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

} // namespace lcs::algorithms
