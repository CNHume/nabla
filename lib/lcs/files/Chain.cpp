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
// 2026-12-18 CNHume  Created Chain class
//
#include "lcs/files/Chain.h"
#include "lcs/Delta.h"
#include "lcs/Types.h"

#include <algorithm>                    // for sort
#include <charconv>                     // for from_chars
#include <format>                       // for format
#include <sstream>                      // for istringstream
#include <stdexcept>                    // for runtime_error
#include <system_error>                 // for errc

namespace lcs::files {

  namespace {
    //
    // Split a chain-format line into its whitespace-separated fields.
    //
    std::vector<std::string> SplitFields(const std::string& line) {
      std::istringstream input(line);
      std::vector<std::string> fields;
      std::string token;
      while (input >> token)
        fields.push_back(token);
      return fields;
    }

    //
    // Parse a non-negative decimal integer.  A leading minus sign, a stray
    // character, or an empty field is a malformed line.
    //
    std::uint64_t ParseUnsigned(
      const std::string& field, std::size_t lineNumber, const std::string& what) {
      std::uint64_t value = 0;
      auto [ptr, ec] = std::from_chars(
        field.data(), field.data() + field.size(), value);
      if (ec != std::errc() || ptr != field.data() + field.size())
        throw std::runtime_error(std::format(
          "chain: line {}: invalid {} '{}'", lineNumber, what, field));
      return value;
    }

    char ParseStrand(const std::string& field, std::size_t lineNumber) {
      if (field.size() != 1 || (field[0] != '+' && field[0] != '-'))
        throw std::runtime_error(std::format(
          "chain: line {}: invalid strand '{}'", lineNumber, field));
      return field[0];
    }
  } // namespace

  std::vector<Chain> ChainFile::Parse(const std::vector<std::string>& lines) {
    std::vector<Chain> chains;
    Chain current;
    auto inChain = false;
    std::uint64_t sumSizeDt = 0;        // sum(size + dt)
    std::uint64_t sumSizeDq = 0;        // sum(size + dq)

    for (std::size_t i = 0; i < lines.size(); ++i) {
      const auto lineNumber = i + 1;
      const auto fields = SplitFields(lines[i]);
      if (fields.empty())
        continue;                       // tolerate blank lines

      if (fields[0] == "chain") {
        if (inChain)
          throw std::runtime_error(std::format(
            "chain: line {}: new chain header before the previous chain "
            "was terminated by a one-field block", lineNumber));

        if (fields.size() != 13)
          throw std::runtime_error(std::format(
            "chain: line {}: header has {} fields, expected 13",
            lineNumber, fields.size()));

        current.score = ParseUnsigned(fields[1], lineNumber, "score");
        current.tName = fields[2];
        current.tSize = ParseUnsigned(fields[3], lineNumber, "tSize");
        current.tStrand = ParseStrand(fields[4], lineNumber);
        current.tStart = ParseUnsigned(fields[5], lineNumber, "tStart");
        current.tEnd = ParseUnsigned(fields[6], lineNumber, "tEnd");
        current.qName = fields[7];
        current.qSize = ParseUnsigned(fields[8], lineNumber, "qSize");
        current.qStrand = ParseStrand(fields[9], lineNumber);
        current.qStart = ParseUnsigned(fields[10], lineNumber, "qStart");
        current.qEnd = ParseUnsigned(fields[11], lineNumber, "qEnd");
        current.id = ParseUnsigned(fields[12], lineNumber, "id");

        if (current.tStart > current.tEnd || current.tEnd > current.tSize)
          throw std::runtime_error(std::format(
            "chain: line {}: target coordinates out of range: "
            "0 <= tStart <= tEnd <= tSize required", lineNumber));
        if (current.qStart > current.qEnd || current.qEnd > current.qSize)
          throw std::runtime_error(std::format(
            "chain: line {}: query coordinates out of range: "
            "0 <= qStart <= qEnd <= qSize required", lineNumber));

        inChain = true;
        sumSizeDt = 0;
        sumSizeDq = 0;
        continue;
      }

      //
      // Block line.
      //
      if (!inChain)
        throw std::runtime_error(std::format(
          "chain: line {}: block line before any chain header", lineNumber));

      if (fields.size() == 3) {
        const auto size = ParseUnsigned(fields[0], lineNumber, "size");
        const auto dt = ParseUnsigned(fields[1], lineNumber, "dt");
        const auto dq = ParseUnsigned(fields[2], lineNumber, "dq");
        if (size == 0)
          throw std::runtime_error(std::format(
            "chain: line {}: block size must be positive", lineNumber));
        current.blocks.push_back(ChainBlock{ size, dt, dq });
        sumSizeDt += size + dt;
        sumSizeDq += size + dq;
      }
      else if (fields.size() == 1) {
        //
        // Terminal block: the chain ends here.
        //
        const auto size = ParseUnsigned(fields[0], lineNumber, "size");
        if (size == 0)
          throw std::runtime_error(std::format(
            "chain: line {}: block size must be positive", lineNumber));
        current.blocks.push_back(ChainBlock{ size, 0, 0 });
        sumSizeDt += size;
        sumSizeDq += size;

        if (sumSizeDt != current.tEnd - current.tStart ||
            sumSizeDq != current.qEnd - current.qStart)
          throw std::runtime_error(std::format(
            "chain: line {}: chain invariant violated: "
            "tEnd - tStart = {} but sum(size + dt) = {}; "
            "qEnd - qStart = {} but sum(size + dq) = {}",
            lineNumber, current.tEnd - current.tStart, sumSizeDt,
            current.qEnd - current.qStart, sumSizeDq));

        chains.push_back(current);
        current = Chain{};
        inChain = false;
      }
      else {
        throw std::runtime_error(std::format(
          "chain: line {}: block line has {} fields, expected 3 or 1",
          lineNumber, fields.size()));
      }
    }

    if (inChain)
      throw std::runtime_error(
        "chain: unexpected end of file: the last chain was not terminated "
        "by a one-field block");

    if (chains.empty())
      throw std::runtime_error("chain: no chains found");

    return chains;
  }

  std::vector<Chain::Segment> Chain::Segments() const {
    std::vector<Segment> segments;
    std::uint64_t ref = tStart;
    std::uint64_t query = qStart;
    for (const auto& block : blocks) {
      segments.push_back(Segment{
        true, ref, ref + block.size, query, query + block.size });
      ref += block.size;
      query += block.size;
      if (block.dt > 0 || block.dq > 0)
        segments.push_back(Segment{
          false, ref, ref + block.dt, query, query + block.dq });
      ref += block.dt;
      query += block.dq;
    }
    return segments;
  }

  std::vector<Chain::Segment> Chain::Gaps() const {
    std::vector<Segment> gaps;
    for (const auto& segment : Segments())
      if (!segment.isBlock)
        gaps.push_back(segment);
    return gaps;
  }

  void Chain::Restore(
    const Segment& segment, std::shared_ptr<Delta>& intervals) const {
    const auto offset1 = static_cast<Index>(segment.refStart);
    const auto offset2 = static_cast<Index>(segment.queryStart);
    for (auto next = intervals; next != nullptr;
         next = dynamic_pointer_cast<Delta>(next->next)) {
      next->begin1 += offset1;
      next->end1 += offset1;
      next->begin2 += offset2;
      next->end2 += offset2;
    }
  }

  Chain::Uncovered Chain::UncoveredRegions(
    const std::vector<Chain>& chains,
    std::uint64_t referenceSize, std::uint64_t querySize) {
    const auto complement =
      [](const std::vector<Chain>& cs, bool isReference, std::uint64_t size) {
        std::vector<Span> spans;
        for (const auto& chain : cs)
          if (isReference)
            spans.push_back(Span{ chain.tStart, chain.tEnd });
          else
            spans.push_back(Span{ chain.qStart, chain.qEnd });
        std::sort(spans.begin(), spans.end(),
          [](const Span& a, const Span& b) {
            return a.start < b.start ||
              (a.start == b.start && a.end < b.end);
          });
        std::vector<Span> merged;
        for (const auto& span : spans) {
          if (merged.empty() || span.start > merged.back().end)
            merged.push_back(span);
          else if (span.end > merged.back().end)
            merged.back().end = span.end;
        }
        std::vector<Span> uncovered;
        std::uint64_t position = 0;
        for (const auto& span : merged) {
          if (position < span.start)
            uncovered.push_back(Span{ position, span.start });
          if (span.end > position)
            position = span.end;
        }
        if (position < size)
          uncovered.push_back(Span{ position, size });
        return uncovered;
      };
    Uncovered uncovered;
    uncovered.reference = complement(chains, true, referenceSize);
    uncovered.query = complement(chains, false, querySize);
    return uncovered;
  }

} // namespace lcs::files
