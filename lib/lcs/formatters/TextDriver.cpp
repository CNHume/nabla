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
// 2026-10-24 CNHume  Delegate layout to Formatter subclasses
// 2026-10-08 CNHume  Created TextDriver class
//
#include "lcs/formatters/TextDriver.h"
#include "lcs/files/Encoding.h"

using namespace std;
using namespace lcs;
using files::CodePoints;
using files::Encoding;

namespace lcs::formatters {

  //
  // Delta Formatters
  //
  // Concatenate elements from the selected side
  //
  u32string TextDriver::Select(
    shared_ptr<Delta> deltas, const CodePoints& s1, const CodePoints& s2,
    bool isright) {
    Length length1, length2;
    Delta::Lengths(deltas, length1, length2);
    u32string buffer;
    buffer.reserve((size_t)(isright ? length2 : length1));
    for (auto next = deltas; next != nullptr;
      next = dynamic_pointer_cast<Delta>(next->next)) {
      auto begin = isright ? next->begin2 : next->begin1;
      auto end = isright ? next->end2 : next->end1;
      auto& s = isright ? s2 : s1;
      for (auto index = begin; index < end; index++)
        buffer.push_back(s[index]);
    }
    return buffer;
  }

  Length TextDriver::Show(
    Formatter& format, shared_ptr<Delta> deltas,
    const CodePoints& s1, const CodePoints& s2,
    const string& label1, const string& label2) {
    format.BeginResult(
      label1, label2, (Length)s1.size(), (Length)s2.size());
    uint32_t ndelta = 0;                // # of deltas
    for (auto next = deltas; next != nullptr;
      next = dynamic_pointer_cast<Delta>(next->next)) {
      auto side1 = MakeSpan(label1, s1, next->begin1, next->end1);
      auto side2 = MakeSpan(label2, s2, next->begin2, next->end2);
      format.Layout(ndelta, side1, side2);
      ndelta++;
    }
    format.EndResult();
    return ndelta;
  }

  SideSpan TextDriver::MakeSpan(
    const string& label, const CodePoints& s,
    Index begin, Index end) {
    SideSpan span;
    span.label = label;
    span.begin = begin;
    span.end = end;
    span.lines.push_back(
      Encoding::ToUtf8(s, (size_t)begin, (size_t)end));
    return span;
  }

} // namespace lcs::formatters
