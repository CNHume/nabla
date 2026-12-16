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
// 2026-10-02 CNHume  Created Normal class
//
#pragma once

#include "lcs/Types.h"
#include "lcs/files/CodePoints.h"

#include <cstdint>                      // for uint32_t
#include <string>
#include <vector>

namespace lcs::files {

  class Normal {
  public:
    static void Normalize(const std::string& input, std::string& output,
      bool ignoreCase = false, bool ignoreSpaceStandard = false,
      const std::string& runSet = "");
    static void NormalCase(std::string& input);
    static void NormalSpace(const std::string& input, std::string& output);
    static void NormalRun(const std::string& input, std::string& output,
      const std::string& runSet);
    static bool IsSpace(char32_t c);        // ASCII + NBSP (word splitting)
    static bool IsCSpace(char32_t c);       // C locale: six ASCII whitespace
    static bool IsUnicodeSpace(char32_t c); // all 25 Unicode White_Space points

    // Code-point normalization used by modes::Text character comparison.
    // Width-preserving: a narrow (one-byte) input normalizes to narrow output,
    // because case folding and the < 256 space points never widen a byte.
    static void Normalize(const CodePoints& input, CodePoints& output,
      bool ignoreCase = false, bool ignoreSpaceStandard = false,
      bool ignoreSpaceUnicode = false, const CodePoints& runSet = {});
    static void Normalize(const CodePoints& input, CodePoints& output,
      std::vector<Index>& mapBegin, std::vector<Index>& mapEnd,
      bool ignoreCase = false, bool ignoreSpaceStandard = false,
      bool ignoreSpaceUnicode = false, const CodePoints& runSet = {});
    static void NormalSpace(const CodePoints& input, CodePoints& output,
      bool ignoreSpaceUnicode = false);
    static void NormalSpace(const CodePoints& input, CodePoints& output,
      std::vector<Index>& mapBegin, std::vector<Index>& mapEnd, bool ignoreSpaceUnicode = false);
    static char32_t ToLower(char32_t c);

    //
    // Equal is the predicate passed to lcs::Trim() for affix trimming.  It
    // reports whether a pair of symbols match under the same case/space
    // normalization the algorithms use.
    //
    class Equal {
    public:
      explicit Equal(bool ignoreCase = false, bool ignoreSpaceStandard = false,
        const std::string& runSet = "")
        : ignoreCase(ignoreCase), ignoreSpaceStandard(ignoreSpaceStandard),
          runSet(runSet) {}

      bool operator()(char32_t x, char32_t y) const;             // code points
      bool operator()(const std::string& x, const std::string& y);  // records

    private:
      bool ignoreCase;
      bool ignoreSpaceStandard;
      std::string runSet;               // -R run symbols, folded by the record trim
      std::string nx, ny;               // scratch buffers reused across calls
    };
  };

} // namespace lcs::files
