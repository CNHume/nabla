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
// 2026-10-15 CNHume  Created RickTime class
//
// See RickTime.h for an overview.
//
#include "lcs/algorithms/RickTime.h"
#include "lcs/algorithms/Analysis.h"
#include "lcs/algorithms/OccurrenceIndex.h"

#include <algorithm>                    // for lower_bound, sort
#include <cstdint>                      // for uint64_t
#include <memory>                       // for make_shared
#include <stdexcept>                    // for runtime_error
#include <unordered_map>                // for symbol-id compression
#include <unordered_set>                // for distinct-symbol counting
#include <vector>

using namespace std;
using namespace lcs;
using files::CodePoints;
using metrics::Progress;
using metrics::Statistics;

namespace lcs::algorithms {

  namespace {
    //
    // Dense "next occurrence" tables for both strings, with a shared symbol-id
    // compression over the union of their code points.  This is the O(ns)
    // preprocessing (s = distinct symbols) that the sweep queries in O(1).
    //
    //[Assert]next1[id][i] is the first position >= i in s1 holding symbol id
    // (m if none) and next2[id][j] the first position >= j in s2 (n if none).
    //
    // The extra sentinel column keeps a "first occurrence > j" probe at a length
    // bound within range.
    //
    template<typename Id>
    struct FlexTables {
      vector<Id> id1;                  // symbol id of s1[i]
      vector<Id> id2;                  // symbol id of s2[j]
      unique_ptr<OccurrenceIndex> index1;  // next occurrence over s1
      unique_ptr<OccurrenceIndex> index2;  // next occurrence over s2
      int64_t m = 0;
      int64_t n = 0;
      int64_t symbols = 0;             // distinct symbols
    };

    // A recorded dominant match (coordinates in the shorter/longer strings).
    struct DomMatch {
      Index i;
      Index j;
    };

    //
    // Assign dense symbol ids to distinct code points.
    //
    template<typename Id>
    Id SymbolId(unordered_map<char32_t, Id>& charToId, char32_t c) {
      auto it = charToId.find(c);
      if (it != charToId.end())
        return it->second;
      auto id = (Id)charToId.size();
      charToId.emplace(c, id);
      return id;
    }

    template<typename Id>
    FlexTables<Id> BuildTables(const CodePoints& s1, const CodePoints& s2) {
      FlexTables<Id> t;
      t.m = (int64_t)s1.size();
      t.n = (int64_t)s2.size();

      unordered_map<char32_t, Id> charToId;
      t.id1.assign((size_t)t.m, 0);
      for (int64_t i = 0; i < t.m; i++)
        t.id1[(size_t)i] = SymbolId(charToId, s1[(size_t)i]);
      t.id2.assign((size_t)t.n, 0);
      for (int64_t j = 0; j < t.n; j++)
        t.id2[(size_t)j] = SymbolId(charToId, s2[(size_t)j]);

      auto s = charToId.size();
      t.symbols = (int64_t)s;
      //
      // Warn at the dense worst case, then build the occurrence index, whose
      // Automatic tier degrades to the bit-packed representations that fit.
      //
      Analysis::WarnTableSize(
        sizeof(Index) * (uint64_t)s * ((uint64_t)t.m + (uint64_t)t.n + 4),
        (uint64_t)s, (uint64_t)t.m, (uint64_t)t.n, "RickTime");
      t.index1 = MakeOccurrenceIndex(t.id1, (size_t)t.m, s);
      t.index2 = MakeOccurrenceIndex(t.id2, (size_t)t.n, s);
      return t;
    }

    FlexTables<Index> BuildTables(const MATCHES& matches, size_t size1, size_t size2) {
      FlexTables<Index> t;
      t.m = (int64_t)size1;
      t.n = (int64_t)size2;

      //
      // Pointer identity compresses symbols: two rows sharing a symbol share the
      // same match-list pointer, so the pointer is the symbol id.
      //
      unordered_map<const INDEXES*, Index> pointerToId;
      vector<const INDEXES*> lists;   // lists[id] = sorted positions of symbol id
      t.id1.assign(size1, NoIndex);
      for (size_t i = 0; i < size1; i++) {
        const auto* matchList = matches[i];
        auto found = pointerToId.find(matchList);
        Index symbolId;
        if (found == pointerToId.end()) {
          symbolId = (Index)lists.size();
          pointerToId.emplace(matchList, symbolId);
          lists.push_back(matchList);
        }
        else {
          symbolId = found->second;
        }
        t.id1[i] = symbolId;
      }

      auto s = lists.size();
      t.symbols = (int64_t)s;
      Analysis::WarnTableSize(
        sizeof(Index) * (uint64_t)s * ((uint64_t)t.m + (uint64_t)t.n + 4),
        (uint64_t)s, (uint64_t)t.m, (uint64_t)t.n, "RickTime");

      //
      // id2[j] = symbol id of s2[j], inverting the match lists.  A position whose
      // symbol never occurs in s1 stays NoIndex; the sweep skips those.
      //
      t.id2.assign(size2, NoIndex);
      for (size_t symbolId = 0; symbolId < s; symbolId++) {
        const auto& list = *lists[symbolId];
        for (auto columnIndex : list)
          t.id2[(size_t)columnIndex] = (Index)symbolId;
      }

      t.index1 = MakeOccurrenceIndex(t.id1, size1, s);
      t.index2 = MakeOccurrenceIndex(t.id2, size2, s);
      return t;
    }
  }

  template<typename Id>
  static Length Sweep(
    shared_ptr<Pair>* pairs, Statistics* statistics,
    Progress* progress, const FlexTables<Id>& t) {
    auto m = t.m;
    auto n = t.n;

    //
    //[Assert]For each class k, rowThresh[k] is the leftmost column of
    // a dominant k-match found so far (n if none) and colThresh[k] the
    // topmost row (m if none).
    //
    // A row-l match (l, j) is a new dominant k-match exactly when
    // j < rowThresh[k], and a column-l match (i, l) when i < colThresh[k];
    // assigning one shrinks the threshold toward the diagonal, which keeps
    // each class an antichain.
    //
    // rowThresh[k] = leftmost column of a dominant k-match (n if none);
    // colThresh[k] = topmost row of a dominant k-match (m if none).
    // Sized m+2 so the "low" index may advance one past the last class.
    //
    vector<Index> rowThresh((size_t)m + 2, (Index)n);
    vector<Index> colThresh((size_t)m + 2, (Index)m);
    rowThresh[0] = NoIndex;            // virtual origin C_0 (unused)
    colThresh[0] = NoIndex;
    int64_t low = 1;                      // smallest class not yet complete

    // findLength (traceLCS == false): superseded under -Aa — the dispatch
    // defers length-only to Myers (dense) or Hunt-Szymanski (sparse); see its
    // two-walls map.  Retained for a direct null-pairs call.
    //
    // Recorded dominant matches, grouped by rank.
    auto traceLCS = pairs != nullptr;
    vector<vector<DomMatch>> byRank;
    if (traceLCS)
      byRank.assign((size_t)m + 2, vector<DomMatch>());

    //
    // Bound the match recording by available memory.  The dense next tables are
    // fixed once built, but byRank grows with the number of dominant matches and
    // is what OOMs RickTime, so abort with a clear diagnostic before the OS
    // OOM-killer does.
    //
    uint64_t records = 0;
    uint64_t recordBudget = 0;
    if (traceLCS)
      recordBudget = Analysis::RecordingBudget(
        (uint64_t)m, (uint64_t)n, (uint64_t)t.symbols);

    //
    // Forward-only pass: one pass over the m diagonals.  At each
    // diagonal l the sweep handles two frontiers in the same pass — row l
    // (dominant matches (l, j) with j >= l, i.e., at/right of the diagonal) and
    // column l (dominant matches (i, l) with i > l, i.e., below the diagonal).
    //
    // There is no separate forward/backward alternation as in Rick (2000); the
    // single pass is possible because each dominant match is found exactly once,
    // via an O(1) next1/next2 occurrence probe.
    //
    for (int64_t l = 0; l < m; l++) {
      //
      // Report the fraction of the forward-only pass completed.
      // The one pass over the m diagonals makes this monotonic.
      //
      if (progress)
        progress->Update((double)l / (double)m);
      //
      //[Assert]On entry to diagonal l every class k < low is complete — its
      // rowThresh/colThresh values are final — because the sweep has already
      // passed the diagonal that could still have produced it.  The row and
      // column sweeps below each advance low by one when their threshold first
      // equals l.
      //
      // Row l: dominant matches (l, j) with j >= l.
      //
      int64_t j;
      if (colThresh[(size_t)low] == (Index)l) {
        // Class C_low is complete: resume from its leftmost column.
        j = (int64_t)t.index2->next(t.id1[(size_t)l], (Index)(rowThresh[(size_t)low] + 1));
        low++;
      }
      else {
        j = (int64_t)t.index2->next(t.id1[(size_t)l], (Index)l);
      }
      auto k = low;
      while (j != n) {
        if ((Index)j < rowThresh[(size_t)k]) {
          auto temp = rowThresh[(size_t)k];
          // dominant k-match (l, j)
          rowThresh[(size_t)k] = (Index)j;
          // a dominant match was found
          records++;
          if (traceLCS) {
            byRank[(size_t)k].push_back({ .i = (Index)l, .j = (Index)j });
            if (records > recordBudget) {
              Analysis::WarnRecordingSize(records, recordBudget);
              throw RickTimeBudgetExceeded(
                "RickTime: match recording would exhaust memory; use -As (RickSpace)");
            }
          }
          j = (int64_t)t.index2->next(t.id1[(size_t)l], (Index)(temp + 1));
        }
        if ((Index)j == rowThresh[(size_t)k])
          j = (int64_t)t.index2->next(t.id1[(size_t)l], (Index)(j + 1));
        k++;
      }

      //
      // Column l: dominant matches (i, l) with i > l.
      //
      int64_t i;
      auto colSymbol = t.id2[(size_t)l];
      if (rowThresh[(size_t)low] == (Index)l) {
        // Class C_low is complete: resume from its topmost row.
        i = colSymbol == IdNoIndex<Id>() ?
          m : (int64_t)t.index1->next(colSymbol, (Index)(colThresh[(size_t)low] + 1));
        low++;
      }
      else {
        i = colSymbol == IdNoIndex<Id>() ?
          m : (int64_t)t.index1->next(colSymbol, (Index)(l + 1));
      }
      k = low;
      while (i != m) {
        if ((Index)i < colThresh[(size_t)k]) {
          auto temp = colThresh[(size_t)k];
          // dominant k-match (i, l)
          colThresh[(size_t)k] = (Index)i;
          // a dominant match was found
          records++;
          if (traceLCS) {
            byRank[(size_t)k].push_back({ .i = (Index)i, .j = (Index)l });
            if (records > recordBudget) {
              Analysis::WarnRecordingSize(records, recordBudget);
              throw RickTimeBudgetExceeded(
                "RickTime: match recording would exhaust memory; use -As (RickSpace)");
            }
          }
          i = (int64_t)t.index1->next(t.id2[(size_t)l], (Index)(temp + 1));
        }
        if ((Index)i == colThresh[(size_t)k])
          i = (int64_t)t.index1->next(t.id2[(size_t)l], (Index)(i + 1));
        k++;
      }
    }

    //
    // LCS length = number of non-empty classes.  A class may hold dominant matches
    // only above/below the diagonal, so either threshold array can witness it.
    //
    Length p = 0;
    for (int64_t k = 1; k <= m; k++)
      if (
        rowThresh[(size_t)k] < (Index)n ||
        colThresh[(size_t)k] < (Index)m)
        p = (Length)k;

    //
    // Reconstruct.  Each rank's dominant matches form an antichain, so sorting
    // by ascending i forces descending j.  Walking backward from the p-th match,
    // the largest-i (k-1)-match with i < current.i is necessarily above-left of
    // the current match (its j < current.j) giving a valid LCS.
    //
    if (traceLCS && p > 0) {
      for (int64_t k = 1; k <= (int64_t)p; k++) {
        auto& v = byRank[(size_t)k];
        sort(v.begin(), v.end(),
          [](const DomMatch& a, const DomMatch& b) { return a.i < b.i; });
      }

      shared_ptr<Pair> chain = nullptr; // ascending: rank 1 .. rank p
      auto ci = byRank[(size_t)p].back().i;
      auto cj = byRank[(size_t)p].back().j;
      chain = make_shared<Pair>(ci, cj, nullptr);
      for (int64_t k = (int64_t)p - 1; k >= 1; k--) {
        const auto& v = byRank[(size_t)k];
        auto it = lower_bound(v.begin(), v.end(), ci,
          [](const DomMatch& m, Index x) { return m.i < x; });
        --it;                             // largest i < ci
        ci = it->i;
        cj = it->j;
        chain = make_shared<Pair>(ci, cj, chain);
      }
      *pairs = chain;
    }
    else if (traceLCS)
      *pairs = nullptr;
    if (statistics) {
      statistics->algorithm = Algorithm::RickTime;
      statistics->records = records;
    }
    return p;
  }

  Length RickTime::Find(
    shared_ptr<Pair>* pairs, Statistics* statistics,
    Progress* progress,
    const CodePoints& s1, const CodePoints& s2) {
    //
    // Count the distinct code points of the union to choose the symbol-id width:
    // uint8_t when the alphabet fits (the genome/ASCII case), Index otherwise.
    //
    unordered_set<char32_t> distinct;
    for (size_t i = 0; i < s1.size(); i++)
      distinct.insert(s1[i]);
    for (size_t i = 0; i < s2.size(); i++)
      distinct.insert(s2[i]);
    auto run = [&](auto t) {
      return Sweep(pairs, statistics, progress, t);
    };
    return distinct.size() < 256 ?
      run(BuildTables<uint8_t>(s1, s2)) :
      run(BuildTables<Index>(s1, s2));
  }

  Length RickTime::Find(
    shared_ptr<Pair>* pairs, Statistics* statistics,
    Progress* progress,
    const MATCHES& matches, Length size1, Length size2) {
    auto t = BuildTables(matches, (size_t)size1, (size_t)size2);
    return Sweep(pairs, statistics, progress, t);
  }

} // namespace lcs::algorithms
