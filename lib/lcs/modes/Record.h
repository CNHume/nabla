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
//
#pragma once

#include "lcs/LCS.h"
#include "lcs/files/Encoding.h"
#include "lcs/metrics/Progress.h"
#include "lcs/metrics/Statistics.h"

#include <cstdint>                      // for uint32_t
#include <memory>                       // for shared_ptr
#include <string>                       // for string
#include <vector>                       // for vector

namespace lcs::modes {

  class Record {
  public:
    typedef std::vector<std::string> RECORDS;

    //
    // isverbose is instance state: the CLI sets it once at construction, so no
    // method below needs to thread it as a parameter.
    //
    explicit Record(bool isverbose = false) : isverbose_(isverbose) {}

    Length Correspondence(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const RECORDS& r1, const RECORDS& r2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false, bool isjoin = false,
      bool isaffix = false, std::uint32_t join = 0, std::uint32_t prefix = 0, std::uint32_t suffix = 0);

    //
    // Difference() returns the difference intervals; matches (optional) is the
    // match output needed by the Edit formatter.  merge=false expands each
    // difference by context (the default view); merge=true merges differences
    // within the combined context and join distance (the unified -u view).
    //
    Length Difference(
      std::shared_ptr<Delta>* differences,
      metrics::Statistics* statistics,
      metrics::Progress* progress,
      std::shared_ptr<Delta>* matches,
      const RECORDS& r1, const RECORDS& r2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false, bool isjoin = false,
      bool isaffix = false,
      std::uint32_t join = 0, std::uint32_t prefix = 0, std::uint32_t suffix = 0,
      bool merge = false);

    Length Compare(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const RECORDS& r1, const RECORDS& r2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false);

    //
    // Affix Trimming first pass: strip the common prefix and suffix, run
    // Compare() on the middle, then restore the affixes to the result.
    //
    Length TrimAndCompare(
      std::shared_ptr<Delta>* intervals, metrics::Statistics* statistics, metrics::Progress* progress,
      const RECORDS& r1, const RECORDS& r2, Algorithm algorithm = Algorithm::Automatic,
      bool ignoreCase = false, bool ignoreSpaceStandard = false);

    static RECORDS Read(const std::string& filename, bool isword,
      const files::Encoding::Kind* overrideKind = nullptr);

  protected:
    static std::uint64_t Match(
      MATCHES& columnsMatchedByRow, STRING_TO_INDEXES_MAP& columnsMatchedByString,
      const RECORDS& r1, const RECORDS& r2,
      bool ignoreCase = false, bool ignoreSpaceStandard = false);

  private:
    bool isverbose_;
  };

} // namespace lcs::modes
