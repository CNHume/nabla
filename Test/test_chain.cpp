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
// 2026-12-18 CNHume  Created chain-format regression tests.
//
// These tests pin the Chain parser: every well-formed chain parses into the
// expected structure, and every malformed one throws a line-numbered
// std::runtime_error.
//
#include "doctest/doctest.h"
#include "lcs/files/Chain.h"

#include <stdexcept>                    // for runtime_error
#include <string>                       // for string
#include <vector>                       // for vector

using namespace lcs;

using namespace std;
using files::Chain;
using files::ChainBlock;
using files::ChainFile;

namespace {
  //
  // A minimal valid chain: target 100 bp, query 100 bp, aligned extent
  // [0, 50) on each, with one 20-bp block, a 5-bp/5-bp gap, and a 25-bp
  // terminal block.
  //
  vector<string> ValidChain() {
    return {
      "chain 0 t 100 + 0 50 q 100 + 0 50 1",
      "20 5 5",
      "25",
    };
  }
} // namespace

TEST_CASE("chain file parses a single valid chain") {
  const auto chains = ChainFile::Parse(ValidChain());
  REQUIRE(chains.size() == 1);
  const auto& c = chains[0];
  CHECK(c.score == 0);
  CHECK(c.tName == "t");
  CHECK(c.tSize == 100);
  CHECK(c.tStrand == '+');
  CHECK(c.tStart == 0);
  CHECK(c.tEnd == 50);
  CHECK(c.qName == "q");
  CHECK(c.qSize == 100);
  CHECK(c.qStrand == '+');
  CHECK(c.qStart == 0);
  CHECK(c.qEnd == 50);
  CHECK(c.id == 1);
  REQUIRE(c.blocks.size() == 2);
  CHECK(c.blocks[0].size == 20);
  CHECK(c.blocks[0].dt == 5);
  CHECK(c.blocks[0].dq == 5);
  CHECK(c.blocks[1].size == 25);
  CHECK(c.blocks[1].dt == 0);
  CHECK(c.blocks[1].dq == 0);
}

TEST_CASE("chain file parses multiple chains") {
  const auto chains = ChainFile::Parse({
    "chain 0 t 100 + 0 50 q 100 + 0 50 1",
    "20 5 5",
    "25",
    "chain 0 a 80 + 0 40 b 60 + 0 40 2",
    "10 2 2",
    "28",
  });
  REQUIRE(chains.size() == 2);
  CHECK(chains[0].tName == "t");
  CHECK(chains[1].tName == "a");
  CHECK(chains[1].qName == "b");
  CHECK(chains[1].blocks[0].size == 10);
  CHECK(chains[1].blocks[1].size == 28);
}

TEST_CASE("chain header field count is validated") {
  // 12 fields instead of 13.
  CHECK_THROWS_AS(ChainFile::Parse({ "chain 0 t 100 + 0 50 q 100 + 0 50" }),
                  runtime_error);
}

TEST_CASE("chain header integer fields are validated") {
  // "x" is not a score.
  CHECK_THROWS_AS(
    ChainFile::Parse({ "chain x t 100 + 0 50 q 100 + 0 50 1" }), runtime_error);
}

TEST_CASE("chain header strand is validated") {
  CHECK_THROWS_AS(
    ChainFile::Parse({ "chain 0 t 100 x 0 50 q 100 + 0 50 1" }), runtime_error);
}

TEST_CASE("chain coordinates are range-checked") {
  // tStart > tEnd.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 50 0 q 100 + 0 50 1", "20 5 5", "25" }), runtime_error);
  // tEnd > tSize.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 0 200 q 100 + 0 50 1", "20 5 5", "25" }), runtime_error);
  // qEnd > qSize.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 0 50 q 100 + 0 200 1", "20 5 5", "25" }), runtime_error);
}

TEST_CASE("chain block fields are validated") {
  // Zero block size.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 0 50 q 100 + 0 50 1", "0 5 5", "25" }), runtime_error);
  // Negative gap fails the unsigned parse.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 0 50 q 100 + 0 50 1", "20 -5 5", "25" }), runtime_error);
  // A two-field block is neither terminal nor gapped.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 0 50 q 100 + 0 50 1", "20 5", "25" }), runtime_error);
}

TEST_CASE("chain invariant is validated") {
  // Terminal size 30 makes sum(size + dt) = 55, but tEnd - tStart = 50.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 0 50 q 100 + 0 50 1", "20 5 5", "30" }), runtime_error);
}

TEST_CASE("chain block before header is rejected") {
  CHECK_THROWS_AS(ChainFile::Parse({ "20 5 5" }), runtime_error);
}

TEST_CASE("unterminated chain is rejected") {
  // Header followed by a gapped block, then end of file: no terminal block.
  CHECK_THROWS_AS(ChainFile::Parse({
    "chain 0 t 100 + 0 50 q 100 + 0 50 1", "20 5 5" }), runtime_error);
}

TEST_CASE("empty chain file is rejected") {
  CHECK_THROWS_AS(ChainFile::Parse({}), runtime_error);
}

TEST_CASE("chain errors carry the line number") {
  try {
    ChainFile::Parse({
      "chain 0 t 100 + 0 50 q 100 + 0 50 1", "20 5 5", "30" });
    FAIL("expected an exception");
  }
  catch (const runtime_error& ex) {
    CHECK(string(ex.what()).find("line 3") != string::npos);
  }
}
