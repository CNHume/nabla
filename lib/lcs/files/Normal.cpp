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
#include "lcs/files/Normal.h"

#include <cctype>                       // for isspace, tolower

using namespace std;
using namespace lcs::files;
using lcs::Index;                       // for the file-local normalize helpers

//
// Normalize() applies the ignoreCase and ignoreSpaceStandard options,
// normalizing records prior to their comparison in Match()
//
void Normal::Normalize(const string& input, string& output,
  bool ignoreCase, bool ignoreSpaceStandard) {
  if (ignoreSpaceStandard)
    NormalSpace(input, output);
  else
    output = input;

  if (ignoreCase)
    NormalCase(output);
}

void Normal::NormalCase(string& input) {
  for (auto& c : input)
    c = (char)tolower((unsigned char)c);                     // normal case
}

void Normal::NormalSpace(const string& input, string& output) {
  // outer (right) trim
  size_t end = input.size();
  while (end > 0 && isspace(input[end - 1]))
    end--;

  output.clear();
  output.reserve(input.size());
  // inner (left) trims
  bool allowSpace = false;
  for (size_t index = 0; index < end; index++) {
    auto c = input[index];

    if (!isspace(c)) {
      output.push_back(c);
      allowSpace = true;
    }
    else if (allowSpace) {
      // normalized space
      output.push_back(' ');
      allowSpace = false;
    }
  }
}

char32_t Normal::ToLower(char32_t c) {
  // ASCII and Latin-1 Supplement one-to-one case mappings.  Full Unicode
  // case folding requires a large table and is intentionally out of scope.
  if (c >= U'A' && c <= U'Z')
    return c + 0x20;
  if ((c >= U'\u00C0' && c <= U'\u00D6') ||
      (c >= U'\u00D8' && c <= U'\u00DE'))
    return c + 0x20;
  return c;
}

//
// IsCSpace() is the comparison-folding predicate for -b (ignoreSpaceStandard):
// the six C-locale whitespace characters, the only whitespace the
// byte-oriented record path can recognize.  NormalSpace() chooses it when
// ignoreSpaceUnicode is false; the -B predicate is IsUnicodeSpace() below.
//
bool Normal::IsCSpace(char32_t c) {
  return c == U' ' || (c >= U'\t' && c <= U'\r');
}

//
// IsSpace() is the word-splitting predicate used by Encoding::ReadWide() in
// word mode (-w) to divide a decoded line into whitespace-delimited words.
// It is a tokenization concern, distinct from the comparison-folding
// predicates below.  It adds No-Break Space (U+00A0) so non-breaking space
// also separates words.
//
bool Normal::IsSpace(char32_t c) {
  return c == U'\u00A0' || IsCSpace(c);
}

//
// Unicode White_Space (White_Space=yes): the six C-locale whitespace
// characters, plus the following 19 code points.
//
//   U+0085  Next Line (NEL)
//   U+00A0  No-Break Space (NBSP)
//   U+1680  Ogham Space Mark
//   U+2000  En Quad
//   U+2001  Em Quad
//   U+2002  En Space
//   U+2003  Em Space
//   U+2004  Three-Per-Em Space
//   U+2005  Four-Per-Em Space
//   U+2006  Six-Per-Em Space
//   U+2007  Figure Space
//   U+2008  Punctuation Space
//   U+2009  Thin Space
//   U+200A  Hair Space
//   U+2028  Line Separator
//   U+2029  Paragraph Separator
//   U+202F  Narrow No-Break Space (NNBSP)
//   U+205F  Medium Mathematical Space (MMSP)
//   U+3000  Ideographic Space
//
bool Normal::IsUnicodeSpace(char32_t c) {
  return IsCSpace(c)
    || c == U'\u0085' || c == U'\u00A0' || c == U'\u1680'
    || (c >= U'\u2000' && c <= U'\u200A')
    || c == U'\u2028' || c == U'\u2029'
    || c == U'\u202F' || c == U'\u205F' || c == U'\u3000';
}

//
// Code-point normalization for modes::Text character comparison, preserving
// the source width.  A narrow (one-byte) input normalizes to narrow output
// because case folding and the < 256 space points never widen a byte; only
// the output container type differs between the narrow and wide paths.
//
namespace {
  template<typename Out>
  void NormalCaseOut(Out& output) {
    for (auto& c : output)
      c = (typename Out::value_type)Normal::ToLower((char32_t)c);
  }

  template<typename Out>
  void NormalSpaceOut(
    const CodePoints& input, Out& output,
    vector<Index>& mapBegin, vector<Index>& mapEnd,
    bool ignoreSpaceUnicode) {
    auto isSpace = ignoreSpaceUnicode ?
      Normal::IsUnicodeSpace : Normal::IsCSpace;
    // outer (right) trim
    size_t end = input.size();
    while (end > 0 && isSpace(input[end - 1]))
      end--;

    output.clear();
    mapBegin.clear();
    mapEnd.clear();
    output.reserve(end);
    mapBegin.reserve(end);
    mapEnd.reserve(end);

    // Skip leading whitespace.
    size_t i = 0;
    while (i < end && isSpace(input[i]))
      i++;

    while (i < end) {
      if (!isSpace(input[i])) {
        output.push_back((typename Out::value_type)input[i]);
        mapBegin.push_back((Index)i);
        mapEnd.push_back((Index)i + 1);
        i++;
      }
      else {
        //
        // Collapse an internal whitespace run to a single space
        // whose original span is the whole run [runStart, i).
        //
        auto runStart = i;
        while (i < end && isSpace(input[i]))
          i++;
        output.push_back((typename Out::value_type)U' ');
        mapBegin.push_back((Index)runStart);
        mapEnd.push_back((Index)i);
      }
    }
  }
}

void Normal::Normalize(const CodePoints& input, CodePoints& output,
  bool ignoreCase, bool ignoreSpaceStandard, bool ignoreSpaceUnicode) {
  auto run = [&](auto out) {
    using Out = decltype(out);
    if (ignoreSpaceStandard || ignoreSpaceUnicode) {
      vector<Index> mapBegin, mapEnd;
      NormalSpaceOut(input, out, mapBegin, mapEnd, ignoreSpaceUnicode);
    }
    else {
      out.reserve(input.size());
      for (size_t i = 0; i < input.size(); i++)
        out.push_back((typename Out::value_type)input[i]);
    }
    if (ignoreCase)
      NormalCaseOut(out);
    return out;
  };
  output = input.narrow() ?
    CodePoints(run(ByteCodePoints{})) :
    CodePoints(run(u32string{}));
}

void Normal::NormalSpace(const CodePoints& input, CodePoints& output,
  bool ignoreSpaceUnicode) {
  vector<Index> mapBegin, mapEnd;
  NormalSpace(input, output, mapBegin, mapEnd, ignoreSpaceUnicode);
}

void Normal::NormalSpace(const CodePoints& input, CodePoints& output,
  vector<Index>& mapBegin, vector<Index>& mapEnd, bool ignoreSpaceUnicode) {
  auto run = [&](auto out) {
    NormalSpaceOut(input, out, mapBegin, mapEnd, ignoreSpaceUnicode);
    return out;
  };
  output = input.narrow() ?
    CodePoints(run(ByteCodePoints{})) :
    CodePoints(run(u32string{}));
}

//
// Equal is the predicate passed to lcs::Trim() for affix trimming.  It
// reports whether two symbols match under the same case/space folding.
//
bool Normal::Equal::operator()(char32_t x, char32_t y) const {
  return ignoreCase ?
    Normal::ToLower(x) == Normal::ToLower(y) : x == y;
}

bool Normal::Equal::operator()(const string& x, const string& y) {
  Normal::Normalize(x, nx, ignoreCase, ignoreSpaceStandard);
  Normal::Normalize(y, ny, ignoreCase, ignoreSpaceStandard);
  return nx == ny;
}
