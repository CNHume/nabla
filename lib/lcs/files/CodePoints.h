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
// 2026-12-14 CNHume  Created CodePoints class
//
// A decoded text sequence stored at the narrowest width that fits: one byte
// per code point when every code point is < 256 (the genome/ASCII case), else
// 32-bit code points.  The read interface is uniformly char32_t, so consumers
// compare code points without knowing which width was chosen.
//
#pragma once

#include <cstddef>                      // for size_t
#include <cstdint>                      // for uint8_t
#include <string>                       // for u32string
#include <utility>                      // for move
#include <variant>                      // for variant
#include <vector>                       // for vector

namespace lcs::files {

  //
  // Code points stored one per byte — only valid when every code point < 256.
  // A vector<uint8_t> rather than a std::basic_string<uint8_t>: the standard
  // does not require char_traits<unsigned char>, so libc++ rejects the string
  // form, and the elements are code points, not UTF-8 encoded bytes.
  //
  using ByteCodePoints = std::vector<uint8_t>;

  class CodePoints {
  public:
    using Narrow = ByteCodePoints;
    using Wide = std::u32string;
    using value_type = char32_t;        // read interface yields code points

    CodePoints() = default;
    CodePoints(Narrow narrow) : data_(std::move(narrow)) {}
    CodePoints(Wide wide) : data_(std::move(wide)) {}

    std::size_t size() const {
      return narrow() ? narrowData().size() : wideData().size();
    }
    bool empty() const { return size() == 0; }

    //
    // The code point at `i`, widened to char32_t.  The narrow alternative is
    // zero-extended, so values in [0, 256) are returned unchanged.
    //
    char32_t operator[](std::size_t i) const {
      return narrow() ? (char32_t)narrowData()[i] : wideData()[i];
    }

    bool narrow() const { return std::holds_alternative<Narrow>(data_); }

    const Narrow& narrowData() const { return std::get<Narrow>(data_); }
    const Wide& wideData() const { return std::get<Wide>(data_); }

    //
    // Code-point equality: two sequences are equal when their code points are,
    // regardless of the width each chose.  The implicit Narrow/Wide constructors
    // let CodePoints compare directly against ByteCodePoints and u32string.
    //
    bool operator==(const CodePoints& rhs) const {
      if (narrow() == rhs.narrow())
        return narrow() ? narrowData() == rhs.narrowData() : wideData() == rhs.wideData();
      if (size() != rhs.size())
        return false;
      for (std::size_t i = 0; i < size(); i++)
        if ((*this)[i] != rhs[i])
          return false;
      return true;
    }
    bool operator!=(const CodePoints& rhs) const { return !(*this == rhs); }

    //
    // A [pos, pos + count) slice at the same width as the source.
    //
    CodePoints substr(std::size_t pos, std::size_t count) const {
      return narrow() ?
        CodePoints(Narrow(narrowData().begin() + pos, narrowData().begin() + pos + count)) :
        CodePoints(Wide(wideData().begin() + pos, wideData().begin() + pos + count));
    }

    //
    // The whole sequence widened to char32_t.  Only the rare normalization and
    // mixed-width paths materialize this copy; the no-op fast path never does.
    //
    Wide AsWide() const {
      return narrow() ?
        Wide(narrowData().begin(), narrowData().end()) :
        wideData();
    }

  private:
    std::variant<Narrow, Wide> data_;
  };

} // namespace lcs::files
