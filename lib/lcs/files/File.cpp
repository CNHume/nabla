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
// 2018-05-11 CNHume  Added word switch
// 2017-07-09 CNHume  Created File class
//
#include "lcs/files/File.h"
#include "lcs/files/Chain.h"
#include "lcs/files/Encoding.h"
#include "lcs/files/Fasta.h"
#include "lcs/formatters/Edit.h"
#include "lcs/formatters/RecordDriver.h"
#include "lcs/formatters/TextDriver.h"
#include "lcs/modes/Record.h"
#include "lcs/modes/Text.h"

#include <format>                       // for format
#include <iostream>                     // for cerr
#include <stdexcept>                    // for runtime_error
#include <utility>                      // for move

using namespace std;
using namespace lcs;
using namespace lcs::files;
using modes::Record;
using modes::Text;
using formatters::Edit;
using formatters::EDIT_INTERVALS;
using formatters::Format;
using formatters::Formatter;
using formatters::RecordDriver;
using formatters::TextDriver;
using metrics::Progress;
using metrics::Statistics;

namespace {
  //
  // Accumulate the chain-anchored coverage statistics.
  //
  void SummarizeChains(
    const vector<Chain>& chains,
    uint64_t referenceSize, uint64_t querySize,
    Statistics* statistics) {
    if (statistics == nullptr)
      return;
    statistics->chainCount = chains.size();
    for (const auto& chain : chains)
      for (const auto& block : chain.blocks) {
        statistics->blockBases += block.size;
        ++statistics->blockCount;
        if (block.dt > 0 || block.dq > 0) {
          statistics->referenceGapBases += block.dt;
          statistics->queryGapBases += block.dq;
          ++statistics->gapCount;
        }
      }
    auto uncovered = Chain::UncoveredRegions(chains, referenceSize, querySize);
    for (const auto& span : uncovered.reference)
      statistics->referenceUncoveredBases += span.end - span.start;
    for (const auto& span : uncovered.query)
      statistics->queryUncoveredBases += span.end - span.start;
    statistics->referenceCoveredBases =
      referenceSize - statistics->referenceUncoveredBases;
    statistics->queryCoveredBases =
      querySize - statistics->queryUncoveredBases;
  }
} // namespace

Length File::Correspondence(
  shared_ptr<Delta>* intervals, Statistics* statistics,
  Progress* progress,
  const Options& options) {
  Length length(0);
  //
  // Labels to be used by the Show() methods:
  //
  auto label1 = options.filename1;
  auto label2 = options.filename2;
  if (statistics) {
    statistics->label1 = label1;
    statistics->label2 = label2;
  }
  const Encoding::Kind* overrideKind =
    options.hasEncoding ? &options.encoding : nullptr;
  auto format = Formatter::Make(
    options.format, options.width);
  if (options.istext) {
    CodePoints s1, s2;
    std::vector<Chain> chains;
    if (options.isquote) {
      // Treat filename arguments as literal strings.
      s1 = Encoding::DecodeUtf8(options.filename1);
      s2 = Encoding::DecodeUtf8(options.filename2);
    }
    else if (options.isfasta) {
      Fasta fasta1 = Fasta::Read(
        options.filename1, options.referenceName, options.referenceIndex,
        overrideKind);
      Fasta fasta2 = Fasta::Read(
        options.filename2, options.queryName, options.queryIndex,
        overrideKind);
      label1 = fasta1.Label();
      label2 = fasta2.Label();
      if (statistics) {
        statistics->label1 = label1;
        statistics->label2 = label2;
      }
      if (options.isverbose) {
        fasta1.Show();
        fasta2.Show();
      }
      if (!options.hasReferenceId)
        fasta1.WarnIgnored();
      if (!options.hasQueryId)
        fasta2.WarnIgnored();
      if (!options.chainFilename.empty()) {
        auto chainRecords = Record::Read(options.chainFilename, false, overrideKind);
        chains = ChainFile::Parse(chainRecords);
        for (const auto& chain : chains) {
          if (chain.tSize != fasta1.Size())
            throw runtime_error(std::format(
              "chain: target size {} does not match reference length {}",
              chain.tSize, fasta1.Size()));
          if (chain.qSize != fasta2.Size())
            throw runtime_error(std::format(
              "chain: query size {} does not match query length {}",
              chain.qSize, fasta2.Size()));
        }
        SummarizeChains(chains, fasta1.Size(), fasta2.Size(), statistics);
        if (statistics)
          statistics->chainLabel = options.chainFilename;
      }
      s1 = fasta1.Sequence();
      s2 = fasta2.Sequence();
    }
    else {
      s1 = Text::Read(options.filename1, overrideKind);
      s2 = Text::Read(options.filename2, overrideKind);
    }
    Text text(options.isverbose);
    length = text.Correspondence(
      intervals, statistics, progress, s1, s2,
      options.algorithm, options.ignoreCase,
      options.ignoreSpaceStandard, options.ignoreSpaceUnicode,
      options.isjoin, options.isaffix,
      options.join, options.prefix, options.suffix,
      Encoding::DecodeUtf8(options.runSymbols),
      chains.empty() ? nullptr : &chains);
    if (intervals != nullptr)
      TextDriver::Show(
        *format, *intervals, s1, s2, label1, label2);
  }
  else {
    auto r1 = Record::Read(options.filename1, options.isword, overrideKind);
    auto r2 = Record::Read(options.filename2, options.isword, overrideKind);
    Record record(options.isverbose);
    length = record.Correspondence(
      intervals, statistics, progress, r1, r2,
      options.algorithm, options.ignoreCase, options.ignoreSpaceStandard,
      options.isjoin, options.isaffix,
      options.join, options.prefix, options.suffix, options.runSymbols);
    if (intervals != nullptr)
      RecordDriver::Show(
        *format, *intervals, r1, r2, label1, label2, options.tabsize);
  }
  return length;
}

Length File::Difference(
  shared_ptr<Delta>* intervals, Statistics* statistics,
  Progress* progress,
  const Options& options) {
  Length length(0);
  //
  // Labels to be used by the Show() methods:
  //
  auto label1 = options.filename1;
  auto label2 = options.filename2;
  if (statistics) {
    statistics->label1 = label1;
    statistics->label2 = label2;
  }
  const Encoding::Kind* overrideKind =
    options.hasEncoding ? &options.encoding : nullptr;
  if (options.istext) {
    // Text mode
    auto format = Formatter::Make(
      options.format, options.width);
    CodePoints s1, s2;
    std::vector<Chain> chains;
    if (options.isquote) {
      // Treat filename arguments as literal strings.
      s1 = Encoding::DecodeUtf8(options.filename1);
      s2 = Encoding::DecodeUtf8(options.filename2);
    }
    else if (options.isfasta) {
      Fasta fasta1 = Fasta::Read(
        options.filename1, options.referenceName, options.referenceIndex,
        overrideKind);
      Fasta fasta2 = Fasta::Read(
        options.filename2, options.queryName, options.queryIndex,
        overrideKind);
      label1 = fasta1.Label();
      label2 = fasta2.Label();
      if (statistics) {
        statistics->label1 = label1;
        statistics->label2 = label2;
      }
      if (options.isverbose) {
        fasta1.Show();
        fasta2.Show();
      }
      if (!options.hasReferenceId)
        fasta1.WarnIgnored();
      if (!options.hasQueryId)
        fasta2.WarnIgnored();
      if (!options.chainFilename.empty()) {
        auto chainRecords = Record::Read(options.chainFilename, false, overrideKind);
        chains = ChainFile::Parse(chainRecords);
        for (const auto& chain : chains) {
          if (chain.tSize != fasta1.Size())
            throw runtime_error(std::format(
              "chain: target size {} does not match reference length {}",
              chain.tSize, fasta1.Size()));
          if (chain.qSize != fasta2.Size())
            throw runtime_error(std::format(
              "chain: query size {} does not match query length {}",
              chain.qSize, fasta2.Size()));
        }
        SummarizeChains(chains, fasta1.Size(), fasta2.Size(), statistics);
        if (statistics)
          statistics->chainLabel = options.chainFilename;
      }
      s1 = fasta1.Sequence();
      s2 = fasta2.Sequence();
    }
    else {
      s1 = Text::Read(options.filename1, overrideKind);
      s2 = Text::Read(options.filename2, overrideKind);
    }
    Text text(options.isverbose);
    length = text.Difference(
      intervals, statistics, progress, s1, s2,
      options.algorithm, options.ignoreCase,
      options.ignoreSpaceStandard, options.ignoreSpaceUnicode,
      options.isjoin, options.isaffix,
      options.join, options.prefix, options.suffix,
      Encoding::DecodeUtf8(options.runSymbols),
      chains.empty() ? nullptr : &chains);
    if (intervals != nullptr)
      TextDriver::Show(
        *format, *intervals, s1, s2, label1, label2);
  }
  else {
    // Record mode
    auto r1 = Record::Read(options.filename1, options.isword, overrideKind);
    auto r2 = Record::Read(options.filename2, options.isword, overrideKind);
    if (options.format == Format::Edit) {
      auto format = Formatter::Make(
        options.format, options.width);
      shared_ptr<Delta> differences;
      shared_ptr<Delta> matches;
      auto pintervals = intervals != nullptr ? &differences : nullptr;
      auto pmatches = intervals != nullptr ? &matches : nullptr;
      const bool merge = true;           // unified view
      Record record(options.isverbose);
      length = record.Difference(
        pintervals, statistics, progress, pmatches, r1, r2,
        options.algorithm, options.ignoreCase, options.ignoreSpaceStandard,
        options.isjoin, options.isaffix,
        options.join, options.prefix, options.suffix, merge, options.runSymbols);
      if (intervals != nullptr) {
        auto editIntervals = Edit::BuildIntervals(
          matches, differences, options.prefix, options.suffix);
        // Identical files do not show any intervals
        if (!editIntervals.empty())
          RecordDriver::Show(
            *format, editIntervals, r1, r2, label1, label2, options.tabsize);
      }
    }
    else {
      auto format = Formatter::Make(
        options.format, options.width);
      Record record(options.isverbose);
      length = record.Difference(
        intervals, statistics, progress, nullptr, r1, r2,
        options.algorithm, options.ignoreCase, options.ignoreSpaceStandard,
        options.isjoin, options.isaffix,
        options.join, options.prefix, options.suffix, false, options.runSymbols);
      if (intervals != nullptr)
        RecordDriver::Show(
          *format, *intervals, r1, r2, label1, label2, options.tabsize);
    }
  }
  return length;
}
