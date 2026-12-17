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
// 2026-12-16 CNHume  Created OccurrenceTable class
//
// The per-position symbol ids and tiered occurrence indices shared by the two
// Rick engines.  rowId[row] is the symbol id of s1[row] and colId[column] that
// of s2[column]; index1/index2 answer next (and optionally prev) occurrence
// queries over s1/s2.  RickTime builds it next-only (needPrev = false, since
// its single forward pass never queries prev); RickSpace derives
// RickSpaceTable and builds it next+prev for its forward/backward contour
// scans.  Id is the symbol-id width: uint8_t for small alphabets, Index
// otherwise; IdNoIndex<Id>() marks a position whose symbol is absent from the
// other string.
//
#pragma once

#include "lcs/Types.h"                   // for Index
#include "lcs/algorithms/OccurrenceIndex.h"

#include <cstdint>                       // for int64_t
#include <memory>                        // for unique_ptr
#include <vector>                        // for vector

namespace lcs::algorithms {

  template<typename Id>
  struct OccurrenceTable {
    std::vector<Id> rowId;               // symbol id of each s1 position
    std::vector<Id> colId;               // symbol id of each s2 position
    std::unique_ptr<OccurrenceIndex> index1;  // occurrence queries over s1
    std::unique_ptr<OccurrenceIndex> index2;  // occurrence queries over s2
    int64_t rows = 0;                    // s1 length
    int64_t columns = 0;                 // s2 length
    int64_t symbols = 0;                 // distinct symbols
  };

} // namespace lcs::algorithms
