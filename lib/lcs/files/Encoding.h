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
// 2026-10-07 CNHume  Created Encoding class
//
#pragma once
//#define KEEP_CRLF                     // Suppress CRLF normalization in modes::Text::Read()
// If KEEP_CRLF is defined, text mode (-T) treats files as one long string,
// leaving Windows (CRLF) vs. Linux (LF) end-of-line distinct.
// -b ignoreSpaceStandard can be used to ignore them.

#include "lcs/files/CodePoints.h"

#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace lcs::files {

  class Encoding {
  public:
    enum Kind {
      None,                             // no BOM detected; decode UTF-8 (was ANSI)
      UTF8,                             // explicit UTF-8 directive (-E UTF8)
      UTF8_BOM, UTF16_BE, UTF16_LE, UTF32_BE, UTF32_LE,
      UTF7, UTF1, UTF_EBCDIC, SCSU, BOCU1, GB18030
    };

    //
    // Parse a case-insensitive label (e.g. "UTF-8", "utf16le") into a Kind;
    // throws std::invalid_argument for any label that does not name a Kind.
    //
    static Kind KindOf(const std::string& name);
    //
    // True for any kind -E can request: UTF-8 or UTF-16/32 variants.
    // False for unused BOM's, or for detected kinds: None, UTF8_BOM.
    //
    static bool IsSupported(Kind kind);

    static std::tuple<Kind, int> GetEncoding(const std::string& buffer);
    static bool IsWide(Kind encoding);
    static std::string ToUtf8(const std::u32string& codePoints);
    static std::string ToUtf8(const CodePoints& codePoints, std::size_t begin, std::size_t end);
    static std::tuple<Kind, int> PeekEncoding(const std::string& filename);
    static std::vector<std::string> ReadWide(
      const std::string& filename, Kind encoding, bool isword, int bomLength);
    static std::string ReadBytes(const std::string& filename);
    static std::u32string DecodeCodePoints(
      const std::string& bytes, Kind encoding);
    static CodePoints DecodeUtf8(std::string_view bytes);
    static CodePoints NormalizeCrlf(CodePoints codePoints);

    const static std::vector<std::vector<unsigned char>> BOM;
    const static std::vector<Kind> encodings;
  };

} // namespace lcs::files
