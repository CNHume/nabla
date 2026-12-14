// Copyright (C) 2017-2026, Christopher N. Hume.  All rights reserved.
//
// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 3 of the License, or (at your option) any later version.
//
// 2026-10-21 CNHume  Created encoding regression tests.
//
// The TankNew fixtures hold the source text re-encoded as UTF-8 (with and
// without BOM), UTF-16 LE/BE, and UTF-32 LE/BE; TankOld holds only the UTF-8
// variants.  Every variant must decode to the identical sequence of code
// points.
//
#include "doctest/doctest.h"
#include "lcs/files/Normal.h"
#include "lcs/modes/Text.h"

#include <string>
#include <vector>

using namespace lcs;

using namespace std;
using files::CodePoints;
using files::Encoding;
using files::Normal;
using modes::Text;

namespace {
  string fixture(const string& name) {
    return string(TEST_DATA_DIR) + "/Test/" + name;
  }

  void checkVariantsDecodeIdentically(const vector<string>& names) {
    CodePoints reference;
    bool first = true;
    for (auto& name : names) {
      auto codePoints = Text::Read(fixture(name));
      CAPTURE(name);
      if (first) {
        reference = codePoints;
        first = false;
      }
      else
        CHECK(codePoints == reference);
    }
    CHECK(!reference.empty());
  }
}

TEST_CASE("TankNew encoding variants decode to identical code points") {
  checkVariantsDecodeIdentically({
    "Encoding/TankNew.cs",
    "Encoding/TankNew_UTF-8.cs",
    "Encoding/TankNew_UTF-16-BE.cs",
    "Encoding/TankNew_UTF-16-LE.cs",
    "Encoding/TankNew_UTF-32-BE.cs",
    "Encoding/TankNew_UTF-32-LE.cs",
  });
}

TEST_CASE("TankOld encoding variants decode to identical code points") {
  checkVariantsDecodeIdentically({
    "Encoding/TankOld.cs",
    "Encoding/TankOld_UTF-8.cs",
  });
}

TEST_CASE("UTF-8 decode picks the narrowest representation") {
  // Pure ASCII fits in a byte and is stored narrow, one code point per byte.
  {
    auto ascii = Encoding::DecodeUtf8("ACGT");
    CHECK(ascii.narrow());
    CHECK(ascii.size() == 4);
    CHECK(ascii == CodePoints(u32string{ U'A', U'C', U'G', U'T' }));
  }
  // A code point >= 256 forces the wide (32-bit) representation.
  {
    auto wide = Encoding::DecodeUtf8("a\xE2\x82\xAC");   // 'a', U+20AC (euro)
    CHECK(!wide.narrow());
    CHECK(wide.size() == 2);
    CHECK(wide[0] == U'a');
    CHECK(wide[1] == U'\u20AC');
  }
}

TEST_CASE("normalization preserves the code-point width") {
  // Case folding stays in byte range, so a narrow input normalizes narrow.
  {
    CodePoints in = Encoding::DecodeUtf8("Hello World");
    CodePoints out;
    Normal::Normalize(in, out, true, false, false);      // -i only
    CHECK(in.narrow());
    CHECK(out.narrow());
    CHECK(out == CodePoints(u32string(U"hello world")));
  }
  // Space collapse stays in byte range, so a narrow input normalizes narrow.
  {
    CodePoints in = Encoding::DecodeUtf8("a\t b");
    CodePoints out;
    Normal::Normalize(in, out, false, true, false);      // -b only
    CHECK(out.narrow());
    CHECK(out == CodePoints(u32string(U"a b")));
  }
  // A wide input stays wide.
  {
    CodePoints in = Encoding::DecodeUtf8("a\xE2\x82\xAC" "b");  // 'a', U+20AC, 'b'
    CodePoints out;
    Normal::Normalize(in, out, true, false, false);      // -i only
    CHECK(!in.narrow());
    CHECK(!out.narrow());
  }
}
