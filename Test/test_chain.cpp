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
#include "lcs/Delta.h"
#include "lcs/files/Chain.h"
#include "lcs/modes/Text.h"

#include <memory>                       // for make_shared
#include <stdexcept>                    // for runtime_error
#include <string>                       // for string
#include <vector>                       // for vector

using namespace lcs;

using namespace std;
using files::Chain;
using files::ChainBlock;
using files::ChainFile;
using files::CodePoints;
using modes::Text;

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

  u32string toU32(const string& s) {
    return u32string(s.begin(), s.end());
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

TEST_CASE("chain segments walk blocks and gaps in order") {
  const auto chain = ChainFile::Parse(ValidChain())[0];
  const auto segments = chain.Segments();
  REQUIRE(segments.size() == 3);
  CHECK(segments[0].isBlock);
  CHECK(segments[0].refStart == 0);
  CHECK(segments[0].refEnd == 20);
  CHECK(segments[0].queryStart == 0);
  CHECK(segments[0].queryEnd == 20);
  CHECK(!segments[1].isBlock);
  CHECK(segments[1].refStart == 20);
  CHECK(segments[1].refEnd == 25);
  CHECK(segments[1].queryStart == 20);
  CHECK(segments[1].queryEnd == 25);
  CHECK(segments[2].isBlock);
  CHECK(segments[2].refStart == 25);
  CHECK(segments[2].refEnd == 50);
  CHECK(segments[2].queryStart == 25);
  CHECK(segments[2].queryEnd == 50);
}

TEST_CASE("chain gaps filter to the divergent segments") {
  const auto chain = ChainFile::Parse(ValidChain())[0];
  const auto gaps = chain.Gaps();
  REQUIRE(gaps.size() == 1);
  CHECK(!gaps[0].isBlock);
  CHECK(gaps[0].refStart == 20);
  CHECK(gaps[0].refEnd == 25);
  CHECK(gaps[0].queryStart == 20);
  CHECK(gaps[0].queryEnd == 25);
}

TEST_CASE("chain restore shifts local intervals asymmetrically") {
  // Asymmetric chain: gap at reference [20,25), query [30,33).
  const auto chain = ChainFile::Parse({
    "chain 0 t 100 + 0 47 q 100 + 10 55 1",
    "20 5 3",
    "22",
  })[0];
  const auto gaps = chain.Gaps();
  REQUIRE(gaps.size() == 1);
  CHECK(gaps[0].refStart == 20);
  CHECK(gaps[0].queryStart == 30);
  auto delta = make_shared<Delta>(2, 1, 5, 4);   // local [2,5) x [1,4)
  chain.Restore(gaps[0], delta);
  CHECK(delta->begin1 == 22);   // 2 + 20
  CHECK(delta->end1 == 25);     // 5 + 20
  CHECK(delta->begin2 == 31);   // 1 + 30
  CHECK(delta->end2 == 34);     // 4 + 30
}

TEST_CASE("chain uncovered regions complement the coverage") {
  const auto chain = ChainFile::Parse({
    "chain 0 t 100 + 0 47 q 100 + 10 55 1",
    "20 5 3",
    "22",
  })[0];
  const auto uncovered = Chain::UncoveredRegions({ chain }, 100, 100);
  REQUIRE(uncovered.reference.size() == 1);
  CHECK(uncovered.reference[0].start == 47);
  CHECK(uncovered.reference[0].end == 100);
  REQUIRE(uncovered.query.size() == 2);
  CHECK(uncovered.query[0].start == 0);
  CHECK(uncovered.query[0].end == 10);
  CHECK(uncovered.query[1].start == 55);
  CHECK(uncovered.query[1].end == 100);
}

TEST_CASE("chain uncovered regions merge overlapping chains") {
  const auto chains = ChainFile::Parse({
    "chain 0 t 100 + 0 30 q 100 + 0 30 1",
    "30",
    "chain 0 t 100 + 20 50 q 100 + 20 50 2",
    "30",
  });
  const auto uncovered = Chain::UncoveredRegions(chains, 100, 100);
  REQUIRE(uncovered.reference.size() == 1);
  CHECK(uncovered.reference[0].start == 50);   // [0,30) U [20,50) = [0,50)
  CHECK(uncovered.reference[0].end == 100);
}

TEST_CASE("chain block counts matching positions, not its length") {
  // ACGT vs AGGT: positions 0, 2, 3 match; position 1 is a substitution.
  // The chain block is ungapped, so its LCS contribution is 3, not 4.
  const auto chains = ChainFile::Parse({
    "chain 0 t 4 + 0 4 q 4 + 0 4 1",
    "4",
  });
  const CodePoints s1 = toU32("ACGT");
  const CodePoints s2 = toU32("AGGT");
  Text text;
  const auto length = text.ChainAndCompare(nullptr, nullptr, nullptr, s1, s2, chains);
  CHECK(length == 3);
}

TEST_CASE("chain block reconstruction emits matching runs") {
  // The substitution at position 1 splits the block into two match runs,
  // [0,1) and [2,4); the mismatch falls out as a difference.
  const auto chains = ChainFile::Parse({
    "chain 0 t 4 + 0 4 q 4 + 0 4 1",
    "4",
  });
  const CodePoints s1 = toU32("ACGT");
  const CodePoints s2 = toU32("AGGT");
  Text text;
  shared_ptr<Delta> deltas;
  const auto length = text.ChainAndCompare(&deltas, nullptr, nullptr, s1, s2, chains);
  CHECK(length == 3);
  REQUIRE(deltas != nullptr);
  CHECK(deltas->begin1 == 0);
  CHECK(deltas->end1 == 1);
  CHECK(deltas->begin2 == 0);
  CHECK(deltas->end2 == 1);
  auto second = dynamic_pointer_cast<Delta>(deltas->next);
  REQUIRE(second != nullptr);
  CHECK(second->begin1 == 2);
  CHECK(second->end1 == 4);
  CHECK(second->begin2 == 2);
  CHECK(second->end2 == 4);
  CHECK(second->next == nullptr);
}

TEST_CASE("chain block folds case when ignoreCase is set") {
  // acgt vs ACGT: case-sensitive sees 0 matches; case-folded sees 4.
  // Soft-masked FASTA (lowercase repeats) relies on -i to fold this.
  const auto chains = ChainFile::Parse({
    "chain 0 t 4 + 0 4 q 4 + 0 4 1",
    "4",
  });
  const CodePoints s1 = toU32("acgt");
  const CodePoints s2 = toU32("ACGT");
  Text text;
  const auto sensitive = text.ChainAndCompare(
    nullptr, nullptr, nullptr, s1, s2, chains,
    Algorithm::Automatic, false, false, false, {});
  CHECK(sensitive == 0);
  const auto folded = text.ChainAndCompare(
    nullptr, nullptr, nullptr, s1, s2, chains,
    Algorithm::Automatic, true, false, false, {});
  CHECK(folded == 4);
}
