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
// 2017-07-04 CNHume  Created Text class
// 2015-01-19 CNHume  Created file
//
#include "lcs/modes/Text.h"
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
#include <iostream>                     // for cout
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
using files::CodePoints;
using files::Encoding;
using files::Normal;
using metrics::Duration;
using metrics::Progress;
using metrics::Statistics;

namespace lcs::modes {

  //
  // Builds the Hunt-Szymanski occurrence tables (a CHAR_TO_INDEXES_MAP over
  // Unicode code points) from already-normalized code points: the caller
  // normalizes once, so Match must not fold again.
  //
  uint64_t Text::Match(
    MATCHES& columnsMatchedByRow, CHAR_TO_INDEXES_MAP& columnsMatchedByChar,
    const CodePoints& s1, const CodePoints& s2) {
    if (ExceedsIndex(s1.size()) || ExceedsIndex(s2.size()))
      throw runtime_error("input exceeds the 32-bit position limit; use nabla64");
    uint64_t count = 0;
    Index index = 0;
    for (size_t i = 0; i < s2.size(); i++)
      columnsMatchedByChar[s2[i]].push_back(index++);

    for (size_t i = 0; i < s1.size(); i++) {
      auto& dq2 = columnsMatchedByChar[s1[i]];
      columnsMatchedByRow.push_back(&dq2);
      count += dq2.size();
    }
  #ifdef SHOW_MATCH_COUNT
    cout << format("count = {} of columnsMatchedByRow\n", count);
  #endif
    return count;
  }

  Length Text::Correspondence(
    shared_ptr<Delta>* intervals, Statistics* statistics, Progress* progress,
    const CodePoints& s1, const CodePoints& s2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard, bool ignoreSpaceUnicode,
    bool isjoin, bool isaffix,
    uint32_t join, uint32_t prefix, uint32_t suffix,
    const CodePoints& runSet,
    const std::vector<files::Chain>* chains) {
    //
    // -a (affix) passes common affixes to the compare algorithm; otherwise
    // common affixes are trimmed first.  A chain list routes to the anchored
    // ChainAndCompare decomposition instead.
    //
    auto compare = isaffix ?
      &Text::Compare : &Text::TrimAndCompare;
    const auto run = [&](shared_ptr<Delta>* iv, Statistics* st, Progress* pr,
                         const CodePoints& a1, const CodePoints& a2, Algorithm alg,
                         bool ic, bool iss, bool isu, const CodePoints& rs) {
      if (chains != nullptr && !chains->empty())
        return ChainAndCompare(iv, st, pr, a1, a2, *chains, alg, ic, iss, isu, rs);
      return (this->*compare)(iv, st, pr, a1, a2, alg, ic, iss, isu, rs);
    };
    if (chains != nullptr && !chains->empty() &&
        (ignoreSpaceStandard || ignoreSpaceUnicode || !runSet.empty()))
      throw runtime_error(
        "chain: -b, -B, and -R are not supported with a chain file");
    //
    // A null interval pointer requests length only: skip the span/context
    // construction and return the length directly.
    //
    if (intervals == nullptr)
      return run(
        nullptr, statistics, progress,
        s1, s2, algorithm,
        ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);

    if (ignoreSpaceStandard || !runSet.empty()) {
      //
      // Compare whitespace-collapsed and/or run-condensed strings, then
      // expand the reported spans back to the original strings.  The number
      // of code points changes under collapse, so indices must be remapped.
      //
      CodePoints t1, t2;
      vector<Index> mapBegin1, mapEnd1, mapBegin2, mapEnd2;
      Normal::Normalize(s1, t1, mapBegin1, mapEnd1,
        ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
      Normal::Normalize(s2, t2, mapBegin2, mapEnd2,
        ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
      auto size1 = t1.size();
      auto size2 = t2.size();
      auto length = run(
        intervals, statistics, progress,
        t1, t2, algorithm,
        false, false, false, CodePoints{});
      Delta::Context(*intervals, size1, size2, prefix, suffix);
      if (isjoin)
        *intervals = Delta::Coalesce(*intervals, join);
      MapDeltas(
        *intervals, mapBegin1, mapEnd1, mapBegin2, mapEnd2, s1.size(), s2.size());
      return length;
    }

    auto length = run(
      intervals, statistics, progress,
      s1, s2, algorithm,
      ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
    auto size1 = s1.size();               // input size
    auto size2 = s2.size();
    Delta::Context(*intervals, size1, size2, prefix, suffix);
    if (isjoin)
      *intervals = Delta::Coalesce(*intervals, join);
    return length;
  }

  Length Text::Difference(
    shared_ptr<Delta>* intervals, Statistics* statistics, Progress* progress,
    const CodePoints& s1, const CodePoints& s2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard, bool ignoreSpaceUnicode,
    bool isjoin, bool isaffix,
    uint32_t join, uint32_t prefix, uint32_t suffix,
    const CodePoints& runSet,
    const std::vector<files::Chain>* chains) {
    //
    // -a (affix) passes common affixes to the compare algorithm; otherwise
    // common affixes are trimmed first.  A chain list routes to the anchored
    // ChainAndCompare decomposition instead.
    //
    auto compare = isaffix ?
      &Text::Compare : &Text::TrimAndCompare;
    const auto run = [&](shared_ptr<Delta>* iv, Statistics* st, Progress* pr,
                         const CodePoints& a1, const CodePoints& a2, Algorithm alg,
                         bool ic, bool iss, bool isu, const CodePoints& rs) {
      if (chains != nullptr && !chains->empty())
        return ChainAndCompare(iv, st, pr, a1, a2, *chains, alg, ic, iss, isu, rs);
      return (this->*compare)(iv, st, pr, a1, a2, alg, ic, iss, isu, rs);
    };
    if (chains != nullptr && !chains->empty() &&
        (ignoreSpaceStandard || ignoreSpaceUnicode || !runSet.empty()))
      throw runtime_error(
        "chain: -b, -B, and -R are not supported with a chain file");
    // A null interval pointer requests length only.
    if (intervals == nullptr)
      return run(
        nullptr, statistics, progress,
        s1, s2, algorithm,
        ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);

    if (ignoreSpaceStandard || !runSet.empty()) {
      CodePoints t1, t2;
      vector<Index> mapBegin1, mapEnd1, mapBegin2, mapEnd2;
      Normal::Normalize(s1, t1, mapBegin1, mapEnd1,
        ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
      Normal::Normalize(s2, t2, mapBegin2, mapEnd2,
        ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
      auto size1 = t1.size();
      auto size2 = t2.size();
      auto length = run(
        intervals, statistics, progress,
        t1, t2, algorithm,
        false, false, false, CodePoints{});
      auto deltas = Delta::Complement(*intervals, size1, size2);
      Delta::Context(deltas, size1, size2, prefix, suffix);
      deltas = isjoin ? Delta::Coalesce(deltas, join) : deltas;
      MapDeltas(
        deltas, mapBegin1, mapEnd1, mapBegin2, mapEnd2, s1.size(), s2.size());
      *intervals = deltas;
      return length;
    }

    auto length = run(
      intervals, statistics, progress, s1, s2,
      algorithm, ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
    auto size1 = s1.size();               // input size
    auto size2 = s2.size();
    auto deltas = Delta::Complement(*intervals, size1, size2);
    Delta::Context(deltas, size1, size2, prefix, suffix);
    *intervals = isjoin ? Delta::Coalesce(deltas, join) : deltas;
    return length;
  }

  Length Text::ChainAndCompare(
    shared_ptr<Delta>* intervals, Statistics* statistics, Progress* progress,
    const CodePoints& s1, const CodePoints& s2,
    const std::vector<files::Chain>& chains, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard, bool ignoreSpaceUnicode,
    const CodePoints& runSet) {
    Length total = 0;
    const auto savedVerbose = isverbose_;
    isverbose_ = false;                 // suppress per-gap Started/Finished lines

    //
    // Matched intervals accumulate into one global Delta when reconstructing.
    //
    shared_ptr<Delta> head = nullptr;
    shared_ptr<Delta> tail = nullptr;
    const auto append = [&](shared_ptr<Delta> delta) {
      if (delta == nullptr)
        return;
      if (head == nullptr)
        head = delta;
      else
        tail->next = delta;
      tail = delta;
      while (tail->next != nullptr)
        tail = dynamic_pointer_cast<Delta>(tail->next);
    };

    //
    // A chain block is a gapless alignment, not an identity: it may still
    // contain substitutions.  Its LCS contribution is therefore the number of
    // matching positions.  When reconstructing, a Match node is emitted per
    // run of consecutive matches; the mismatching positions fall out as
    // differences.
    //
    const auto compareBlock = [&](const files::Chain::Segment& segment) -> Length {
      const auto size = segment.refEnd - segment.refStart;
      Length matches = 0;
      Index runStart = 0;
      auto inRun = false;
      const Normal::Equal equal(ignoreCase);
      const auto flushRun = [&](std::uint64_t end) {
        if (inRun) {
          if (intervals != nullptr) {
            auto node = make_shared<Delta>(
              (Index)segment.refStart + runStart, (Index)segment.queryStart + runStart,
              (Index)segment.refStart + (Index)end, (Index)segment.queryStart + (Index)end);
            node->kind = EditKind::Match;
            append(node);
          }
          inRun = false;
        }
      };
      for (std::size_t i = 0; i < (std::size_t)size; ++i) {
        if (equal(
          s1[(size_t)segment.refStart + i], s2[(size_t)segment.queryStart + i])) {
          if (!inRun) {
            runStart = (Index)i;
            inRun = true;
          }
          ++matches;
        }
        else {
          flushRun(i);
        }
      }
      flushRun(size);
      return matches;
    };

    //
    // Count the gaps up front so the progress bar reports the chain workload
    // (the LCS work) rather than the per-gap progress of the selected engine.
    //
    std::uint64_t totalGaps = 0;
    for (const auto& chain : chains)
      for (const auto& block : chain.blocks)
        if (block.dt > 0 || block.dq > 0)
          ++totalGaps;

    std::uint64_t processedGaps = 0;
    for (const auto& chain : chains) {
      for (const auto& segment : chain.Segments()) {
        if (segment.isBlock) {
          total += compareBlock(segment);
        }
        else {
          auto gap1 = s1.substr(
            (size_t)segment.refStart, (size_t)(segment.refEnd - segment.refStart));
          auto gap2 = s2.substr(
            (size_t)segment.queryStart, (size_t)(segment.queryEnd - segment.queryStart));
          shared_ptr<Delta> gapDeltas = nullptr;
          //
          // Suppress the per-gap bar and advance the chain-level bar after each
          // gap, so -P reports the overall workload.
          //
          total += Compare(
            intervals != nullptr ? &gapDeltas : nullptr,
            statistics, nullptr, gap1, gap2, algorithm,
            ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
          if (gapDeltas != nullptr) {
            chain.Restore(segment, gapDeltas);
            append(gapDeltas);
          }
          if (progress && totalGaps > 0) {
            ++processedGaps;
            progress->Update((double)processedGaps / (double)totalGaps);
          }
        }
      }
    }

    if (intervals != nullptr) {
      //
      // The chains may overlap (segmental duplications), so the matches built
      // in chain order can conflict — the same reference span matched to two
      // query spans.  Sort by coordinates and coalesce the overlapping matches
      // (like -j) so the reconstruction sees a valid, monotone match set.
      //
      if (head != nullptr) {
        vector<shared_ptr<Delta>> matches;
        for (auto next = head; next != nullptr;
             next = dynamic_pointer_cast<Delta>(next->next))
          matches.push_back(next);
        sort(matches.begin(), matches.end(),
          [](const shared_ptr<Delta>& a, const shared_ptr<Delta>& b) {
            return a->begin1 < b->begin1 ||
              (a->begin1 == b->begin1 && a->begin2 < b->begin2);
          });
        for (size_t i = 0; i + 1 < matches.size(); ++i)
          matches[i]->next = matches[i + 1];
        if (!matches.empty())
          matches.back()->next = nullptr;
        head = Delta::Coalesce(matches.empty() ? nullptr : matches.front(), 0);
      }
      *intervals = head;
    }
    if (progress)
      progress->Finish();
    isverbose_ = savedVerbose;
    return total;
  }

  //
  // -v diagnostic label: "single-byte" announces the narrow (1 byte per code
  // point) representation, "32-bit" the wide fallback.
  //
  static const char* WidthLabel(const CodePoints& s) {
    return s.narrow() ? "single-byte" : "32-bit";
  }

  //
  // Returns `s` unchanged when no normalization was requested, otherwise the
  // normalized copy in `scratch`.  Skipping the copy keeps the genome-scale
  // path from holding a second copy of each input when normalization is a
  // no-op (the common case for FASTA sequences).
  //
  static const CodePoints& NormalizeIfNeeded(
    const CodePoints& s, CodePoints& scratch,
    bool ignoreCase, bool ignoreSpaceStandard, bool ignoreSpaceUnicode,
    const CodePoints& runSet) {
    if (ignoreCase || ignoreSpaceStandard || ignoreSpaceUnicode || !runSet.empty()) {
      Normal::Normalize(s, scratch, ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
      return scratch;
    }
    return s;
  }

  Length Text::Compare(
    shared_ptr<Delta>* deltas, Statistics* statistics, Progress* progress,
    const CodePoints& s1, const CodePoints& s2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard, bool ignoreSpaceUnicode,
    const CodePoints& runSet) {
    if (isverbose_) {
      cerr << format("Started at {}\n", Duration::WallClock());
      cerr << format("Code points: {} over s1 and {} over s2.\n",
        WidthLabel(s1), WidthLabel(s2));
    }
    Duration duration;                    // time the algorithm
    //
    // A null delta pointer is the length-only flag: forward it to the
    // algorithm as a null pairs pointer so it skips reconstruction.
    //
    shared_ptr<Pair> pairs;
    auto ppairs = deltas != nullptr ? &pairs : nullptr;
    Length length;
    int64_t findDistance = -1;            // D from the dispatch probe, when known

    //
    // Length-only: the Rick engines' findLength is superseded by Myers (dense)
    // and Hunt-Szymanski (sparse), so an explicit -As/-At defers to the
    // automatic findLength dispatch, which announces its choice under -v.
    //
    if (deltas == nullptr &&
        (algorithm == Algorithm::RickSpace || algorithm == Algorithm::RickTime)) {
      if (isverbose_)
        cerr << format("Length-only {} defers to automatic findLength dispatch.\n",
          Statistics::NameOf(algorithm));
      algorithm = Algorithm::Automatic;
    }

    //
    // Normalize once, before the dispatch: the probe, the match count, and the
    // chosen algorithm must all see the same code points.  With no folding
    // requested a1/a2 alias s1/s2, so the genome path holds no second copy.
    //
    CodePoints ns1, ns2;
    const auto& a1 = NormalizeIfNeeded(s1, ns1, ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);
    const auto& a2 = NormalizeIfNeeded(s2, ns2, ignoreCase, ignoreSpaceStandard, ignoreSpaceUnicode, runSet);

    if (algorithm == Algorithm::Automatic) {
      //
      // Heuristic dispatch.  The findLength feasibility map has two walls and
      // no third owner: N*D (Myers, dense) and r*log n (Hunt-Szymanski, sparse).
      // The dispatch probes Myers against the N*D wall (FindThreshold for
      // length-only, EditThreshold for reconstruction), then routes sparse
      // inputs to Hunt-Szymanski and the dense remainder to RickTime
      // (length-only) or RickSpace (reconstruction) — the marginal, superseded
      // dense-divergent fallback.
      //
      unordered_map<char32_t, uint64_t> count1, count2;
      for (size_t i = 0; i < a1.size(); i++)
        count1[a1[i]]++;
      for (size_t i = 0; i < a2.size(); i++)
        count2[a2[i]]++;
      uint64_t matches = 0;
      for (const auto& [symbol, count] : count1) {
        auto found = count2.find(symbol);
        if (found != count2.end())
          matches += count * found->second;
      }
      string reason;
      auto threshold = deltas == nullptr ?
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
        else if (deltas == nullptr) {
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
      // Myers is symmetric in its two strings, so no shorter-first swap and no
      // occurrence tables; a1/a2 were normalized above, so run the edit-graph
      // sweep directly.  Find() guards the D budget and aborts on dissimilar input.
      //
      if (deltas == nullptr && findDistance >= 0)
        length = Myers::FindLength(statistics, (Length)a1.size(), (Length)a2.size(), findDistance);
      else
        length = Myers::Find(ppairs, statistics, a1, a2);
      break;
    }
    case Algorithm::Matches: {
      CHAR_TO_INDEXES_MAP columnsMatchedByChar;
      MATCHES columnsMatchedByRow;        // holds references into columnsMatchedByChar
      auto count = Match(columnsMatchedByRow, columnsMatchedByChar, a1, a2);
      Analysis::WarnMatchCount(count, a1.size(), a2.size());
      length = HuntSzymanski::Find(ppairs, progress, columnsMatchedByRow);
      if (statistics) {
        statistics->algorithm = Algorithm::Matches;
        statistics->matches = count;
      }
      break;
    }
    case Algorithm::RickSpace:
    case Algorithm::RickTime: {
      //
      // Both Rick variants assume m <= n: scan the shorter string, table the longer.
      // a1/a2 were normalized above, so swap on the normalized lengths because
      // whitespace collapse can change which is shorter.
      //
      RickSpace rick(isverbose_);
      auto isswapped = a2.size() < a1.size();
      const auto& shorter = isswapped ? a2 : a1;
      const auto& longer = isswapped ? a1 : a2;
      if (algorithm == Algorithm::RickTime) {
        try {
          length = RickTime::Find(ppairs, statistics, progress, shorter, longer);
        }
        catch (const RickTimeBudgetExceeded&) {
          if (isverbose_)
            cerr << "RickTime: recording overflowed.  Falling back to RickSpace.\n";
          length = rick.Find(ppairs, statistics, progress, shorter, longer);
        }
      }
      else {
        length = rick.Find(ppairs, statistics, progress, shorter, longer);
      }
      if (algorithm == Algorithm::RickSpace && statistics && progress == nullptr && isverbose_)
        //
        // RickSpace is memory-safe but slow on near-identical inputs, the
        // regime where RickTime is ~2.6x faster when it fits.  The suggestion
        // is advisory, so emit it only under -v, and suppress it while a
        // progress bar is active so it cannot interleave with the bar.
        //
        Analysis::SuggestRickTime(
          length + statistics->trimmed,
          shorter.size() + statistics->trimmed,
          longer.size() + statistics->trimmed,
          statistics->candidates, statistics->symbols);
      if (isswapped)
        for (auto pair = pairs; pair != nullptr; pair = pair->next)
          swap(pair->begin1, pair->begin2);
      break;
    }
    default:
      throw runtime_error("Unknown LCS algorithm");
    }

    if (progress)
      progress->Finish();
    if (deltas != nullptr)
      *deltas = Delta::Coalesce(pairs);
    duration.Stop();
    if (statistics)
      statistics->elapsedMicroseconds = (uint64_t)duration.ElapsedMicroseconds();
    if (isverbose_)
      cerr << format("Finished at {}\n", Duration::WallClock());
    return length;
  }

  Length Text::TrimAndCompare(
    shared_ptr<Delta>* deltas, Statistics* statistics, Progress* progress,
    const CodePoints& s1, const CodePoints& s2, Algorithm algorithm,
    bool ignoreCase, bool ignoreSpaceStandard, bool ignoreSpaceUnicode,
    const CodePoints& runSet) {
    //
    // Affix Trimming: strip the maximal common prefix and suffix,
    // run Compare() on what remains in-between, then restore the
    // affixes to the result.
    //
    // Common Affixes are forced LCS members, so the length grows by
    // prefix + suffix and middle match runs shift right by prefix.
    //
    // Equal() compares code points with case folding only.
    // Whitespace was collapsed prior to this method being called.
    //
    // -R condenses runs of run symbols to a single instance.  Condense before
    // trimming so a run in a common affix is counted once, not once per symbol.
    // Length-only calls take this path; reconstruction pre-condenses in
    // Correspondence/Difference with remapping, so runSet arrives empty there.
    //
    CodePoints cr1, cr2;
    const CodePoints* p1 = &s1;
    const CodePoints* p2 = &s2;
    const auto condense = !runSet.empty();
    if (condense) {
      Normal::Normalize(s1, cr1, ignoreCase, false, false, runSet);
      Normal::Normalize(s2, cr2, ignoreCase, false, false, runSet);
      p1 = &cr1;
      p2 = &cr2;
    }
    const auto effIgnoreCase = condense ? false : ignoreCase;
    if (ExceedsIndex(p1->size()) || ExceedsIndex(p2->size()))
      throw runtime_error("input exceeds the 32-bit position limit; use nabla64");
    Index prefix = 0, suffix = 0;
    Trim(*p1, *p2, Normal::Equal(effIgnoreCase), prefix, suffix);

    if (statistics) {
      statistics->trimmed = prefix + suffix;
      if (isverbose_) {
        if (prefix > 0)
          cerr << format("trimmed {} prefix characters.\n", prefix);
        if (suffix > 0)
          cerr << format("trimmed {} suffix characters.\n", suffix);
      }
    }

    //
    // The compare algorithm only receives the trimmed middle.  Copy the middle
    // when the trim shortens the input; otherwise compare the strings in place.
    //
    CodePoints m1, m2;
    if (prefix > 0 || suffix > 0) {
      m1 = p1->substr((size_t)prefix, p1->size() - (size_t)prefix - (size_t)suffix);
      m2 = p2->substr((size_t)prefix, p2->size() - (size_t)prefix - (size_t)suffix);
    }
    const CodePoints& a1 = prefix > 0 || suffix > 0 ? m1 : *p1;
    const CodePoints& a2 = prefix > 0 || suffix > 0 ? m2 : *p2;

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
        Delta::Restore(*deltas, prefix, suffix, p1->size(), p2->size());
      return length;
    }

    auto length = Compare(
      deltas, statistics, progress,
      a1, a2, algorithm,
      effIgnoreCase, ignoreSpaceStandard, ignoreSpaceUnicode);

    //
    // Restore the affixes: shift the middle match runs right by prefix and
    // bracket them with the prefix and suffix match runs.  Length-only calls
    // (null deltas) skip this reconstruction and just grow the length.
    //
    length += prefix + suffix;
    if (deltas != nullptr)
      Delta::Restore(*deltas, prefix, suffix, p1->size(), p2->size());
    return length;
  }

  CodePoints Text::Read(const string& filename, const Encoding::Kind* overrideKind) {
    auto bytes = Encoding::ReadBytes(filename);

    //
    // An explicit -E kind bypasses BOM detection, so bomLength stays zero;
    // otherwise sniff the BOM.
    //
    auto encoding = Encoding::None;
    auto bomLength = 0;
    if (overrideKind != nullptr)
      encoding = *overrideKind;
    else {
      auto [detected, length] = Encoding::GetEncoding(bytes);
      encoding = detected;
      bomLength = length;
    }

    // Strip any BOM bytes, then decode.  An explicit -E strips nothing.
    if (bomLength > 0)
      bytes.erase(0, (size_t)bomLength);

    CodePoints codePoints;
    if (Encoding::IsWide(encoding))
      codePoints = CodePoints(Encoding::DecodeCodePoints(bytes, encoding));
    else
      codePoints = Encoding::DecodeUtf8(bytes);
  #ifdef KEEP_CRLF
    //
    // Treat file as one long string without end-of-line normalization.
    // CR and LF can be ignored via -b.
    //
    return codePoints;
  #else
    //
    // Normalize CRLF to LF so -t text will ignore end-of-line differences
    // as is done for Record::Read()
    //
    return Encoding::NormalizeCrlf(std::move(codePoints));
  #endif
  }

  void Text::MapDeltas(shared_ptr<Delta> deltas,
    const vector<Index>& mapBegin1, const vector<Index>& mapEnd1,
    const vector<Index>& mapBegin2, const vector<Index>& mapEnd2,
    size_t size1, size_t size2) {
    for (auto next = deltas; next != nullptr;
      next = dynamic_pointer_cast<Delta>(next->next)) {
      MapSide(next->begin1, next->end1, mapBegin1, mapEnd1, size1);
      MapSide(next->begin2, next->end2, mapBegin2, mapEnd2, size2);
    }
  }

  void Text::MapSide(Index& begin, Index& end,
    const vector<Index>& mapBegin, const vector<Index>& mapEnd,
    size_t size) {
    if (begin < end) {
      begin = mapBegin[begin];
      end = mapEnd[end - 1];
    }
    else {
      // Empty interval: map to the corresponding original position.
      auto pos = begin < mapBegin.size() ?
        mapBegin[begin] : (Index)size;
      begin = pos;
      end = pos;
    }
  }

} // namespace lcs::modes
