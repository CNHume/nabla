// Copyright (C) 2026, Christopher N. Hume.  All rights reserved.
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
// 2026-11-01 CNHume  Created Formatter factory
//
#include "lcs/formatters/Formatter.h"

#include "lcs/formatters/Cigar.h"
#include "lcs/formatters/Edit.h"
#include "lcs/formatters/Parallel.h"
#include "lcs/formatters/Sequential.h"

#include <memory>                       // for make_unique
#include <stdexcept>                    // for runtime_error

namespace lcs::formatters {

  //
  // Replace tabs with spaces to the next tabsize-column stop, so each
  // character occupies one display column.
  //
  std::string ExpandTabs(const std::string& text, std::uint32_t tabsize) {
    if (tabsize == 0)                   // avoid division by zero
      tabsize = 1;
    std::string out;
    size_t column = 0;
    for (auto c : text) {
      if (c == '\t') {
        auto spaces = tabsize - column % tabsize;
        out.append(spaces, ' ');
        column += spaces;
      }
      else {
        out.push_back(c);
        column++;
      }
    }
    return out;
  }

  //
  // Build the formatter selected by the format specifier.
  //
  std::unique_ptr<Formatter> Formatter::Make(
    Format format, std::uint32_t width) {
    switch (format) {
    case Format::CIGAR:
      return std::make_unique<Cigar>();
    case Format::Edit:
      return std::make_unique<Edit>();
    case Format::Parallel:
      return std::make_unique<Parallel>(width);
    case Format::Sequential:
      return std::make_unique<Sequential>();
    default:
      throw std::runtime_error("Unknown format");
    }
  }

} // namespace lcs::formatters
