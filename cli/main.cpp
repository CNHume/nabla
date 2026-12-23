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
// 2017-07-09 CNHume  Created File class
// 2017-07-04 CNHume  Created modes::Record class
// 2017-06-29 CNHume  Added Command class
// 2015-04-29 CNHume  Added support for isjoin
// 2015-04-25 CNHume  Repurposed infix as join
// 2015-04-18 CNHume  Added parse_uint32()
// 2014-12-18 CNHume  Created file
//
// Purpose:
//
// This program implements a solution to the Longest Common Subsequence
// (LCS) Problem based on the Hunt and Szymanski algorithm.  Please see
// the overview provided in "Doc/LCS Overview.md"
//
#include "Command.h"
#include "lcs/files/File.h"
#include "lcs/metrics/ProgressBar.h"
#include "lcs/metrics/Statistics.h"

#include <cstdlib>                      // for EXIT_FAILURE, EXIT_SUCCESS
#include <format>                       // for format
#include <iostream>                     // for cout, cerr
#include <locale>

using namespace std;
using namespace lcs;
using namespace cli;
using files::File;
using metrics::ProgressBar;
using metrics::Statistics;

namespace {
  //
  // Select a UTF-8 locale if the platform supports it.  Fall back to the
  // environment locale, or to the classic "C" locale.
  //
  // A std::locale(name) declaration can throw std::runtime_error when the
  // requested locale is unavailable.  For exxample: ".UTF-8" in a minimal
  // container, or LC_ALL/LANG=C.UTF-8 when glibc < 2.35.  So each attempt
  // is guarded.
  //
  std::locale selectLocale() {
    try {
      return std::locale(".UTF-8");
    }
    catch (const std::exception&) {
      // Fall through to the environment locale.
    }
    try {
      return std::locale("");
    }
    catch (const std::exception&) {
      // Fall through to the classic "C" locale.
    }
    return std::locale::classic();
  }

  //
  // Print the chain-anchored coverage report: the two-line summary,
  // or the per-side breakdown under -v.
  //
  void PrintChainReport(const Statistics& statistics, bool verbose) {
    if (verbose) {
      const auto refOverlap =
        statistics.blockBases + statistics.referenceGapBases > statistics.referenceCoveredBases;
      const auto qryOverlap =
        statistics.blockBases + statistics.queryGapBases > statistics.queryCoveredBases;
      cerr << format("anchored: {:L} chains, {:L} blocks\n",
        statistics.chainCount, statistics.blockCount);
      cerr << format("  reference: {:L} uncovered + {:L} covered bp; {:L} block + {:L} gap bp{}\n",
        statistics.referenceUncoveredBases, statistics.referenceCoveredBases,
        statistics.blockBases, statistics.referenceGapBases, refOverlap ? "*" : "");
      cerr << format("  query:     {:L} uncovered + {:L} covered bp; {:L} block + {:L} gap bp{}\n",
        statistics.queryUncoveredBases, statistics.queryCoveredBases,
        statistics.blockBases, statistics.queryGapBases, qryOverlap ? "*" : "");
      if (refOverlap || qryOverlap)
        cerr << "\n* The covered sum = block bp + gap bp exceeds covered bp due to overlap.\n";
    }
    else {
      const auto gapBases = statistics.referenceGapBases + statistics.queryGapBases;
      const auto uncoveredBases =
        statistics.referenceUncoveredBases + statistics.queryUncoveredBases;
      cerr << format("Anchored: {:L} chains; {:L} uncovered bp\n",
        statistics.chainCount, uncoveredBases);
      cerr << format("  blocks: {:L} blocks, {:L} block bp\n",
        statistics.blockCount, statistics.blockBases);
      cerr << format("  gaps:   {:L} gaps, {:L} gap bp\n",
        statistics.gapCount, gapBases);
    }
  }
}  // namespace

//
// command line application entry point
//
int main(int argc, char* argv[]) {
  auto errorLevel = EXIT_FAILURE;
  //
  // Use UTF-8 for the global runtime, and for the standard
  // streams if the platform supports it.  See selectLocale().
  //
  std::locale::global(selectLocale());
  std::cout.imbue(std::locale());
  std::cerr.imbue(std::locale());

  try {
    Command command;
    command.Parse(argc, argv);

    shared_ptr<Delta> intervals;
    auto pintervals = command.islength ?
      nullptr : &intervals;

    Statistics statistics;
    ProgressBar progressBar;
    auto progress = command.isprogress ?
      &progressBar : nullptr;
    auto length = command.iscorrespondence ?
      File::Correspondence(pintervals, &statistics, progress, command) :
      File::Difference(pintervals, &statistics, progress, command);

    if (command.isverbose || command.islength)
      cerr << format(
        std::locale(), "LCS Length = {:L}\n", length);
    if (statistics.chainCount > 0)
      PrintChainReport(statistics, command.isverbose);
    if (command.isverbose)
      cerr << statistics.DurationReport();

    errorLevel = EXIT_SUCCESS;
  }
  catch (exception& ex) {
    cerr << ex.what() << std::endl;
  }
  catch (...) {
    cout << "exception" << std::endl;
    throw;
  }
#ifdef _DEBUG
  cout << "Press Enter";
  char c;
  cin.getline(&c, 1);
#endif
  return errorLevel;
}
