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
// 2017-07-09 CNHume  Moved Command overloads to File class
// 2017-07-04 CNHume  Created Record class
// 2015-01-19 CNHume  Created file
//
#include "lcs/modes/Record.h"
#include "lcs/Trim.h"
#include "lcs/algorithms/Analysis.h"
#include "lcs/metrics/Duration.h"
#include "lcs/files/Encoding.h"
#include "lcs/algorithms/HuntSzymanski.h"
#include "lcs/algorithms/Myers.h"
#include "lcs/files/Normal.h"
#include "lcs/algorithms/RickSpace.h"
#include "lcs/algorithms/RickTime.h"

#include <algorithm>                    // for min
#include <format>                       // for format
#include <fstream>                      // for ifstream
#include <iostream>                     // for cout
#include <sstream>                      // for istringstream
#include <stdexcept>                    // for runtime_error
#include <unordered_map>                // for symbol counts
#include <utility>                      // for swap

using namespace std;
using namespace lcs;
using algorithms::Analysis;
using algorithms::HuntSzymanski;
using algorithms::Myers;
using algorithms::RickSpace;
using algorithms::RickTime;
using algorithms::RickTimeBudgetExceeded;
using files::Encoding;
using files::Normal;
using metrics::Duration;
using metrics::Progress;
using metrics::Statistics;

namespace lcs::modes {

  //
  // Returns `s` unchanged when no normalization was requested, otherwise the
  // normalized record in `scratch`.  Skipping the copy avoids a second record
  // string per input when normalization is a no-op (the record-path corollary
  // to the text-path normalization fast path).
  //
  static const string& NormalizeIfNeeded(
    const string& s, string& scratch, bool ignoreCase, bool ignoreSpaceStandard,
    const string& runSet) {
    if (ignoreCase || ignoreSpaceStandard || !runSet.empty()) {
      Normal::Normalize(s, scratch, ignoreCase, ignoreSpaceStandard, runSet);
      return scratch;
    }
    return s;
  }

  //
  // Find Matches
  //
  // Match() avoids m*n comparisons by interning each distinct (already
  // normalized) record to a dense id and storing the match lists keyed by that
  // id.  The record-string keys live only in the transient interning table and
  // are released when Match() returns; matchLists outlives it because
  // columnsMatchedByRow holds pointers into it.
  //
  uint64_t Record::Match(
    MATCHES& columnsMatchedByRow, MATCH_LISTS& matchLists,
    const RECORDS& r1, const RECORDS& r2) {
    if (ExceedsIndex(r1.size()) || ExceedsIndex(r2.size()))
      throw runtime_error("input exceeds the 32-bit position limit; use nabla64");
    uint64_t count = 0;
    unordered_map<string, Index> stringToId;
    Index index = 0;
    for (const auto& key : r2) {
      auto [found, inserted] = stringToId.try_emplace(key, (Index)matchLists.size());
      if (inserted)
        matchLists.emplace_back();
      matchLists[(size_t)found->second].push_back(index++);
    }

    for (const auto& key : r1) {
      auto [found, inserted] = stringToId.try_emplace(key, (Index)matchLists.size());
      if (inserted)
        matchLists.emplace_back();
      auto& dq2 = matchLists[(size_t)found->second];
      columnsMatchedByRow.push_back(&dq2);
      count += dq2.size();
    }
  #ifdef SHOW_MATCH_COUNT
    cout << format(
      std::locale(), "count = {:L} of columnsMatchedByRow\n", count);
  #endif
    return count;
  }

  Length Record::Correspondence(
    shared_ptr<Delta>* intervals, Statistics* statistics, Progress* progress,
    const RECORDS& r1, const RECORDS& r2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard,
    bool isjoin, bool isaffix,
    uint32_t join, uint32_t prefix, uint32_t suffix, const string& runSet) {
    //
    // -a (affix) passes common affixes to the compare algorithm;
    // otherwise common affixes are trimmed first.
    //
    auto compare = isaffix ?
      &Record::Compare : &Record::TrimAndCompare;
    if (intervals == nullptr)
      return (this->*compare)(
        nullptr, statistics, progress,
        r1, r2, algorithm,
        ignoreCase, ignoreSpaceStandard, runSet);

    auto length = (this->*compare)(
      intervals, statistics, progress,
      r1, r2, algorithm,
      ignoreCase, ignoreSpaceStandard, runSet);
    auto size1 = r1.size();               // input size
    auto size2 = r2.size();
    Delta::Context(*intervals, size1, size2, prefix, suffix);
    if (isjoin)
      *intervals = Delta::Coalesce(*intervals, join);
    return length;
  }

  Length Record::Difference(
    shared_ptr<Delta>* differences,
    Statistics* statistics,
    Progress* progress,
    shared_ptr<Delta>* matches,
    const RECORDS& r1, const RECORDS& r2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard,
    bool isjoin, bool isaffix,
    uint32_t join, uint32_t prefix, uint32_t suffix, bool merge,
    const string& runSet) {
    //
    // -a (affix) passes common affixes to the compare algorithm;
    // otherwise common affixes are trimmed first.
    //
    auto compare = isaffix ?
      &Record::Compare : &Record::TrimAndCompare;
    if (differences == nullptr)
      return (this->*compare)(
        nullptr, statistics, progress,
        r1, r2, algorithm,
        ignoreCase, ignoreSpaceStandard, runSet);

    shared_ptr<Delta> localMatches;
    auto length = (this->*compare)(
      &localMatches, statistics, progress,
      r1, r2, algorithm,
      ignoreCase, ignoreSpaceStandard, runSet);
    auto size1 = r1.size();               // input size
    auto size2 = r2.size();
    auto deltas = Delta::Complement(localMatches, size1, size2);
    if (merge) {
      //
      // Unified -u: merge differences whose context (prefix + suffix) would
      // overlap, plus the join distance, so the @@ hunks stay non-overlapping.
      //
      auto distance = prefix + suffix + (isjoin ? join : 0);
      deltas = Delta::Coalesce(deltas, distance);
    }
    else {
      //
      // Default view: expand each difference by context,
      // then optionally coalesce nearby differences.
      //
      Delta::Context(deltas, size1, size2, prefix, suffix);
      deltas = isjoin ? Delta::Coalesce(deltas, join) : deltas;
    }
    *differences = deltas;
    if (matches != nullptr)
      *matches = localMatches;
    return length;
  }

  Length Record::Compare(
    shared_ptr<Delta>* intervals, Statistics* statistics, Progress* progress,
    const RECORDS& r1, const RECORDS& r2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard, const string& runSet) {
    if (isverbose_)
      cerr << format("Started at {}\n", Duration::WallClock());
    Duration duration;                    // time the algorithm
    shared_ptr<Pair> pairs;
    auto ppairs = intervals != nullptr ? &pairs : nullptr;
    Length length;
    bool isswapped = false;
    int64_t findDistance = -1;            // D from the dispatch probe, when known

    //
    // Length-only: the Rick engines' findLength is superseded by Myers (dense)
    // and Hunt-Szymanski (sparse), so an explicit -As/-At defers to the
    // automatic findLength dispatch, which announces its choice under -v.
    //
    if (intervals == nullptr &&
        (algorithm == Algorithm::RickSpace || algorithm == Algorithm::RickTime)) {
      if (isverbose_)
        cerr << format("Length-only {} defers to automatic findLength dispatch.\n",
          Statistics::NameOf(algorithm));
      algorithm = Algorithm::Automatic;
    }

    //
    // Normalize once, before the dispatch: the probe, the match count, and the
    // chosen algorithm must all see the same records.  Normalization preserves
    // record indices, so positions map 1:1 back to r1/r2.  With no folding
    // requested a1/a2 alias r1/r2, so no copy is made.
    //
    RECORDS nr1, nr2;
    const RECORDS* p1 = &r1;
    const RECORDS* p2 = &r2;
    if (ignoreCase || ignoreSpaceStandard || !runSet.empty()) {
      nr1.reserve(r1.size());
      nr2.reserve(r2.size());
      string buffer;
      for (const auto& it : r1)
        nr1.push_back(NormalizeIfNeeded(it, buffer, ignoreCase, ignoreSpaceStandard, runSet));
      for (const auto& it : r2)
        nr2.push_back(NormalizeIfNeeded(it, buffer, ignoreCase, ignoreSpaceStandard, runSet));
      p1 = &nr1;
      p2 = &nr2;
    }
    const RECORDS& a1 = *p1;
    const RECORDS& a2 = *p2;

    if (algorithm == Algorithm::Automatic) {
      //
      // Heuristic dispatch over records.  The findLength feasibility map
      // has two walls and no third owner: N*D (Myers, dense) and r*log n
      // (Hunt-Szymanski, sparse).  The dispatch probes Myers against the N*D
      // wall, then routes sparse inputs to Hunt-Szymanski and the dense
      // remainder to RickTime (length-only) or RickSpace (reconstruction) —
      // the marginal, superseded dense-divergent fallback.
      //
      unordered_map<string, uint64_t> count1, count2;
      for (const auto& rec : a1)
        count1[rec]++;
      for (const auto& rec : a2)
        count2[rec]++;
      uint64_t matches = 0;
      for (const auto& [symbol, count] : count1) {
        auto found = count2.find(symbol);
        if (found != count2.end())
          matches += count * found->second;
      }
      string reason;
      auto threshold = intervals == nullptr ?
        Analysis::FindThreshold : Analysis::EditThreshold;
      auto d = Myers::ProbeDistance(
        a1, a2, (int64_t)threshold);
      if (d >= 0) {
        algorithm = Algorithm::EditDistance;
        findDistance = d;
        reason = format("Myers edit distance {} is within the {} threshold",
          d, threshold);
      }
      else {
        auto shorter = min(a1.size(), a2.size());
        if (matches <= Analysis::SparseMatchCount * shorter) {
          algorithm = Algorithm::Matches;
          reason = format("{} matches are sparse", matches);
        }
        else if (intervals == nullptr) {
          // Length-only: RickTime's find phase is fastest, and it records
          // nothing, so no memory budget is involved.
          algorithm = Algorithm::RickTime;
          reason = format(
            "{} matches are dense.  Trying RickTime (for LCS Length).", matches);
        }
        else {
          // Interval reconstruction: RickTime's O(d log d) dominant-match sort is
          // more expensive than RickSpace's divide-and-conquer, so reconstruct
          // directly in linear space.
          algorithm = Algorithm::RickSpace;
          reason = format(
            "{} matches are dense.  Trying RickSpace (for LCS Trace).", matches);
        }
      }
      if (isverbose_)
        cerr << format("Selected {} because {}\n",
          Statistics::NameOf(algorithm), reason);
    }

    switch (algorithm) {
    case Algorithm::EditDistance: {
      //
      // Myers is symmetric and needs no match lists; a1/a2 were normalized
      // above, so positions map 1:1 back to r1/r2.  findLength reuses the
      // dispatch probe's D; findTrace runs the full sweep.
      //
      if (intervals == nullptr && findDistance >= 0)
        length = Myers::FindLength(statistics, (Length)a1.size(), (Length)a2.size(), findDistance);
      else
        length = Myers::Find(ppairs, statistics, a1, a2);
      break;
    }
    case Algorithm::Matches:
    case Algorithm::RickSpace:
    case Algorithm::RickTime: {
      //
      // The Rick variants assume m <= n, so swap for them; Hunt-Szymanski
      // is symmetric.  Match() consumes the (possibly swapped) inputs, so
      // the swap must precede the shared match-list build.  a1/a2 are the
      // normalized records, so Match() must not fold again.
      //
      RickSpace rick(isverbose_);
      isswapped = algorithm != Algorithm::Matches && a2.size() < a1.size();
      const auto& shorter = isswapped ? a2 : a1;
      const auto& longer = isswapped ? a1 : a2;
      MATCH_LISTS matchLists;
      MATCHES columnsMatchedByRow;      // holds pointers into matchLists
      auto count = Match(columnsMatchedByRow, matchLists, shorter, longer);
      if (algorithm == Algorithm::Matches) {
        Analysis::WarnMatchCount(count, shorter.size(), longer.size());
        length = HuntSzymanski::Find(ppairs, progress, columnsMatchedByRow);
        if (statistics) {
          statistics->algorithm = Algorithm::Matches;
          statistics->matches = count;
        }
      }
      else if (algorithm == Algorithm::RickSpace) {
        length = rick.Find(
          ppairs, statistics, progress, columnsMatchedByRow,
          (Length)shorter.size(), (Length)longer.size());
      }
      else {
        try {
          length = RickTime::Find(
            ppairs, statistics, progress, columnsMatchedByRow,
            (Length)shorter.size(), (Length)longer.size());
        }
        catch (const RickTimeBudgetExceeded&) {
          if (isverbose_)
            cerr << "RickTime: recording overflowed.  Falling back to RickSpace.\n";
          length = rick.Find(
            ppairs, statistics, progress, columnsMatchedByRow,
            (Length)shorter.size(), (Length)longer.size());
        }
      }
      break;
    }
    default:
      throw runtime_error("Unknown LCS algorithm");
    }

    if (progress)
      progress->Finish();
    if (intervals != nullptr) {
      if (isswapped)
        for (auto pair = pairs; pair != nullptr; pair = pair->next)
          swap(pair->begin1, pair->begin2);
      *intervals = Delta::Coalesce(pairs);
    }
    duration.Stop();
    if (statistics)
      statistics->elapsedMicroseconds = (uint64_t)duration.ElapsedMicroseconds();
    if (isverbose_)
      cerr << format("Finished at {}\n", Duration::WallClock());
    return length;
  }

  Length Record::TrimAndCompare(
    shared_ptr<Delta>* deltas, Statistics* statistics, Progress* progress,
    const RECORDS& r1, const RECORDS& r2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard, const string& runSet) {
    //
    // Affix Trimming: strip the maximal common prefix and suffix,
    // run Compare() on what remains in-between, then restore the
    // affixes to the result.
    //
    // Common Affixes are forced LCS members, so the length grows by
    // prefix + suffix and middle match runs shift right by prefix.
    //
    // Equal() compares records under the same case/space normalization
    // the algorithms use.
    //
    if (ExceedsIndex(r1.size()) || ExceedsIndex(r2.size()))
      throw runtime_error("input exceeds the 32-bit position limit; use nabla64");
    Index prefix = 0, suffix = 0;
    Trim(r1, r2, Normal::Equal(ignoreCase, ignoreSpaceStandard, runSet), prefix, suffix);

    if (statistics) {
      statistics->trimmed = prefix + suffix;
      if (isverbose_) {
        if (prefix > 0)
          cerr << format("trimmed {} prefix records.\n", prefix);
        if (suffix > 0)
          cerr << format("trimmed {} suffix records.\n", suffix);
      }
    }

    //
    // The compare algorithm only receives the trimmed middle.  Copy the middle
    // when the trim shortens the input; otherwise compare the records in place.
    //
    RECORDS m1, m2;
    if (prefix > 0 || suffix > 0) {
      m1.assign(r1.begin() + prefix, r1.end() - suffix);
      m2.assign(r2.begin() + prefix, r2.end() - suffix);
    }
    const RECORDS& a1 = prefix > 0 || suffix > 0 ? m1 : r1;
    const RECORDS& a2 = prefix > 0 || suffix > 0 ? m2 : r2;

    //
    // If an empty input, or affix trimming results in an empty middle,
    // the LCS consists of the affixes; and the compare can be skipped.
    //
    if (a1.empty() || a2.empty()) {
      if (statistics)
        statistics->algorithm = Algorithm::None;
      if (isverbose_)
        cerr << "One of the inputs was either empty, or trimmed in its entirety: "
          "Skipping compare.\n";
      Length length = prefix + suffix;
      if (deltas != nullptr)
        Delta::Restore(*deltas, prefix, suffix, r1.size(), r2.size());
      return length;
    }

    auto length = Compare(
      deltas, statistics, progress,
      a1, a2, algorithm,
      ignoreCase, ignoreSpaceStandard, runSet);

    //
    // Restore the affixes: shift the middle match runs right by prefix and
    // bracket them with the prefix and suffix match runs.  Length-only calls
    // (null deltas) skip this reconstruction and just grow the length.
    //
    length += prefix + suffix;
    if (deltas != nullptr)
      Delta::Restore(*deltas, prefix, suffix, r1.size(), r2.size());
    return length;
  }

  //
  // RECORDS Reader
  //
  Record::RECORDS Record::Read(
    const string& filename, bool isword, const Encoding::Kind* overrideKind) {
    //
    // An explicit -E kind bypasses BOM detection, so bomLength stays zero;
    // nullptr sniffs the BOM as usual.
    //
    auto encoding = Encoding::None;
    auto bomLength = 0;
    if (overrideKind != nullptr)
      encoding = *overrideKind;
    else {
      auto [detected, length] = Encoding::PeekEncoding(filename);
      encoding = detected;
      bomLength = length;
    }

    if (Encoding::IsWide(encoding))
      return Encoding::ReadWide(filename, encoding, isword, bomLength);

    ifstream input(filename, ios::binary);

    if (input.fail()) {
      auto message = format("{} not found", filename);
      throw runtime_error(message);
    }

    RECORDS records;
    string buffer;
    auto count = 0;
    while (getline(input, buffer)) {
      if (!buffer.empty() && buffer.back() == '\r')
        buffer.pop_back();                // Strip CRLF terminator.
      auto record = buffer;
      if (count == 0 && bomLength > 0)
        record = &buffer[bomLength];

      if (isword) {
        istringstream iss(record);
        string token;
        while (!iss.eof()) {
          iss >> token;
          records.push_back(token);
        }
      }
      else
        records.push_back(record);
      count++;
    }

    input.close();
  #ifdef SHOW_MATCH_COUNT
    cout << format(
      "{} records read from {}\n",
      records.size(), filename);
  #endif
    return records;
  }

} // namespace lcs::modes
