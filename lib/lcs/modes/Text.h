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
// 2026-10-24 CNHume  Renamed LCSString to Text
// 2017-07-04 CNHume  Created LCSString class
//
#pragma once

#include "lcs/LCS.h"
#include "lcs/files/Chain.h"
#include "lcs/files/CodePoints.h"
#include "lcs/files/Encoding.h"
#include "lcs/metrics/Progress.h"
#include "lcs/metrics/Statistics.h"

#include <cstdint>                      // for uint32_t
#include <memory>                       // for shared_ptr
#include <string>                       // for string, u32string
#include <unordered_map>                //[C++11]
#include <vector>

namespace lcs::modes {

  class Text {
  public:
    //
    // isverbose is instance state: the CLI sets it once at construction, so no
    // method below needs to thread it as a parameter.
    //
    explicit Text(bool isverbose = false) : isverbose_(isverbose) {}

    Length Correspondence(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const files::CodePoints& s1, const files::CodePoints& s2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false, bool ignoreSpaceUnicode = false,
      bool isjoin = false, bool isaffix = false,
      std::uint32_t join = 0, std::uint32_t prefix = 0, std::uint32_t suffix = 0,
      const files::CodePoints& runSet = {},
      const std::vector<files::Chain>* chains = nullptr);

    Length Difference(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const files::CodePoints& s1, const files::CodePoints& s2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false, bool ignoreSpaceUnicode = false,
      bool isjoin = false, bool isaffix = false,
      std::uint32_t join = 0, std::uint32_t prefix = 0, std::uint32_t suffix = 0,
      const files::CodePoints& runSet = {},
      const std::vector<files::Chain>* chains = nullptr);

    Length Compare(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const files::CodePoints& s1, const files::CodePoints& s2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false, bool ignoreSpaceUnicode = false,
      const files::CodePoints& runSet = {});

    //
    // Affix Trimming first pass: strip the common prefix and suffix, run
    // Compare() on the middle, then restore the affixes to the result.
    //
    Length TrimAndCompare(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const files::CodePoints& s1, const files::CodePoints& s2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false, bool ignoreSpaceUnicode = false,
      const files::CodePoints& runSet = {});

    //
    // Anchored decomposition: count each chain block's matching positions
    // (a gapless block may still hold substitutions) and run Compare() on the
    // inter-block gaps, restored to global coordinates.
    //
    Length ChainAndCompare(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const files::CodePoints& s1, const files::CodePoints& s2,
      const std::vector<files::Chain>& chains, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false, bool ignoreSpaceUnicode = false,
      const files::CodePoints& runSet = {});

    static files::CodePoints Read(const std::string& filename,
      const files::Encoding::Kind* overrideKind = nullptr);

    //
    // String Methods compare individual Unicode code points rather than
    // UTF-8 bytes, so multi-byte characters are never split or partially
    // matched during the comparison.
    //
  protected:
    typedef std::unordered_map<char32_t, INDEXES> CHAR_TO_INDEXES_MAP;

    static std::uint64_t Match(
      MATCHES& columnsMatchedByRow, CHAR_TO_INDEXES_MAP& columnsMatchedByChar,
      const files::CodePoints& s1, const files::CodePoints& s2);

  private:
    bool isverbose_;
    // Map normalized-space Delta intervals back to original-space spans.
    static void MapDeltas(
      std::shared_ptr<Delta> deltas,
      const std::vector<Index>& mapBegin1, const std::vector<Index>& mapEnd1,
      const std::vector<Index>& mapBegin2, const std::vector<Index>& mapEnd2,
      std::size_t size1, std::size_t size2);
    static void MapSide(
      Index& begin, Index& end,
      const std::vector<Index>& mapBegin, const std::vector<Index>& mapEnd,
      std::size_t size);
  };

} // namespace lcs::modes
