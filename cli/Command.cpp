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
// 2017-06-29 CNHume  Created file
//
// Usage:
//
// The usage synopsis is the `usageSynopsis` string below, printed by -h and
// thrown by Parse() when the command line fails to parse.
//
#include "Command.h"
#include "lcs/files/Fasta.h"
#include "lcs/files/Host.h"
#include "SuspectDash.h"
#include "Version.h"

#include <charconv>                     // for from_chars
#include <cstdlib>                      // for EXIT_SUCCESS, exit
#include <cstring>                      // for strlen
#include <format>                       // for format
#include <iostream>                     // for cout
#include <stdexcept>                    // for invalid_argument, runtime_error

using namespace std;
using namespace lcs;
using files::Host;
using files::ParseRecordId;
using formatters::Format;

namespace {
  constexpr const char* usageSynopsis =
    "Usage: nabla [-a <affix>] [-A <a|d|m|s|t>] [-b] [-B] [-c chainfile] [-C] "
    "[-E <encoding>] [-F] [-G] [-h] [-H] [-i] [-j <join>] [-l] [-p <prefix>] "
    "[-P] [-q <record_id>] [-Q] [-r <record_id>] [-s <suffix>] [-t <tabsize>] "
    "[-T] [-u] [-v] [-V] [-w] [-X] [-y] [-Y <width>] file1 file2";

  // -u default context
  constexpr uint32_t edit_context_affix = 3;
}

namespace cli {

  string Command::arg_msg(const string& s, const string& name) {
    return std::format("Invalid {}: {}", name, s);
  }

  uint32_t Command::parse_uint32(const char* s, const string& name) {
    //
    // std::from_chars parses only digits: leading whitespace, a sign, and the
    // empty string are all rejected, and overflow sets result_out_of_range.
    //
    uint32_t value = 0;
    const auto last = s + strlen(s);
    auto [ptr, ec] = from_chars(s, last, value);
    if (ec != errc() || ptr != last)
      throw invalid_argument(arg_msg(s, name));
    return value;
  }

  //
  // command line parser
  //
  void Command::Parse(int argc, char* argv[]) {
    auto usage = false;
    auto isgapped = false;              // -G given
    auto isparallel = false;            // -y given
    auto isprefix = false;              // -p given
    auto issuffix = false;              // -s given
    auto isunified = false;             // -u given
    auto n = 1;                         // skip verb
    for (; n < argc && !usage; n++) {   // parse any switches
      char* token = argv[n];
      auto len = strlen(token);
      if (len < 1 || token[0] != '-') {
        auto message = SuspectDashMessage(token);
        if (message.empty())            // not a switch
          break;
        throw runtime_error(message);   // switch typed with a suspect dash
      }
      else if (len < 2)
        usage = true;
      else if (len == 2 && token[1] == '-') {
        n++;                            // skip the -- operand delimiter
        break;                          // end of switches
      }
      else {                            // parse single character switch
        switch (token[1]) {
        case 'a':                       // the affix switch (set prefix and suffix)
          if (len > 2)                  // whitespace optional
            prefix = suffix = parse_uint32(&token[2], "affix");
          else if (n + 1 < argc)        // whitespace allowed
            prefix = suffix = parse_uint32(argv[++n], "affix");
          else
            usage = true;
          isprefix = issuffix = true;
          break;

        case 'A':                       // the algorithm switch
        {
          //
          // Parse algorithm specifier: a=automatic, d=edit distance, m=matches,
          // s=space, t=time.  Allow leading spaces -A d (as in -j, -p, -s).
          //
          const char* specifier = nullptr;
          if (len > 2)                  // Same token
            specifier = &token[2];
          else if (n + 1 < argc && strlen(argv[n + 1]) == 1)
            specifier = argv[++n];      // Next token
          else {
            usage = true;               // -A requires one specifier-letter
            break;
          }
          switch (specifier[0]) {
          case 'a':
            algorithm = Algorithm::Automatic;
            break;
          case 'd':
            algorithm = Algorithm::EditDistance;
            break;
          case 'm':
            algorithm = Algorithm::Matches;
            break;
          case 's':
            algorithm = Algorithm::RickSpace;
            break;
          case 't':
            algorithm = Algorithm::RickTime;
            break;
          default:
            usage = true;               // unknown algorithm
          }
        }
        break;

        case 'b':                       // the ignoreSpaceStandard switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            ignoreSpaceStandard = true;
          break;

        case 'B':                       // the ignore Unicode White_Space switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else {
            ignoreSpaceStandard = true; // -B implies -b (Unicode White_Space ⊃ C)
            ignoreSpaceUnicode = true;
          }
          break;

        case 'E':                       // the encoding switch (explicit input encoding)
        {
          const char* name = nullptr;
          if (len > 2)                  // whitespace optional
            name = &token[2];
          else if (n + 1 < argc)        // whitespace allowed
            name = argv[++n];
          else
            usage = true;               // -E requires an encoding kind

          if (name != nullptr) {
            auto kind = files::Encoding::KindOf(name);
            if (!files::Encoding::IsSupported(kind)) {
              auto message = std::format("encoding not supported: {}", name);
              throw invalid_argument(message);
            }
            encoding = kind;
            hasEncoding = true;
          }
        }
        break;

        case 'c':                       // the chainfile switch
        {
          const char* filename = nullptr;
          if (len > 2)                  // whitespace optional
            filename = &token[2];
          else if (n + 1 < argc)        // whitespace allowed
            filename = argv[++n];
          else
            usage = true;               // -c requires a filename

          if (filename != nullptr)
            chainFilename = filename;
        }
        break;

        case 'C':                       // the correspondence switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            iscorrespondence = true;
          break;

        case 'F':                       // the fasta switch, which implies text
          if (len > 2)                  // superfluous value specified
            usage = true;
          else {
            isfasta = true;
            istext = true;              // -F implies -T
          }
          break;

        case 'G':                       // the gapped alignment (CIGAR) switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else {
            format = Format::CIGAR;
            isgapped = true;
          }
          break;

        case 'h':                       // the help switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            ishelp = true;
          break;

        case 'H':                       // the host switch (early exit)
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            ishost = true;
          break;

        case 'i':                       // the ignoreCase switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            ignoreCase = true;
          break;

        case 'j':                       // the join switch
          isjoin = true;
          if (len > 2)                  // whitespace optional
            join = parse_uint32(&token[2], "join");
          else if (n + 1 < argc)        // whitespace allowed
            join = parse_uint32(argv[++n], "join");
          else
            usage = true;
          break;

        case 'l':                       // the length-only switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            islength = true;
          break;

        case 'p':                       // the prefix switch
          if (len > 2)                  // whitespace optional
            prefix = parse_uint32(&token[2], "prefix");
          else if (n + 1 < argc)        // whitespace allowed
            prefix = parse_uint32(argv[++n], "prefix");
          else
            usage = true;
          isprefix = true;
          break;

        case 'P':                       // the progress bar switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            isprogress = true;
          break;

        case 'q':                       // the query (file2) FASTA record switch
        {
          const char* id = nullptr;
          if (len > 2)                  // whitespace optional
            id = &token[2];
          else if (n + 1 < argc)        // whitespace allowed
            id = argv[++n];
          else
            usage = true;

          hasQueryId = true;
          isfasta = true;               // -q implies -F
          istext = true;                // -F implies -T
          if (id != nullptr)
            ParseRecordId(id, queryName, queryIndex);
        }
        break;

        case 'Q':                       // the quote switch, which implies text
          if (len > 2)                  // superfluous value specified
            usage = true;
          else {
            isquote = true;
            istext = true;              // -Q implies -T
          }
          break;

        case 'r':                       // the reference (file1) FASTA record switch
        {
          const char* id = nullptr;
          if (len > 2)                  // whitespace optional
            id = &token[2];
          else if (n + 1 < argc)        // whitespace allowed
            id = argv[++n];
          else
            usage = true;

          hasReferenceId = true;
          isfasta = true;               // -r implies -F
          istext = true;                // -F implies -T
          if (id != nullptr)
            ParseRecordId(id, referenceName, referenceIndex);
        }
        break;

        case 'R':                       // the condense-runs switch
        {
          const char* symbols = nullptr;
          if (len > 2)                  // whitespace optional
            symbols = &token[2];
          else if (n + 1 < argc)        // whitespace allowed
            symbols = argv[++n];
          else
            usage = true;               // -R requires a symbol string

          if (symbols != nullptr)
            runSymbols = symbols;
        }
        break;

        case 's':                       // the suffix switch
          if (len > 2)                  // whitespace optional
            suffix = parse_uint32(&token[2], "suffix");
          else if (n + 1 < argc)        // whitespace allowed
            suffix = parse_uint32(argv[++n], "suffix");
          else
            usage = true;
          issuffix = true;
          break;

        case 't':                       // the tab size switch (parallel layout)
          if (len > 2)                  // whitespace optional
            tabsize = parse_uint32(&token[2], "tabsize");
          else if (n + 1 < argc)        // whitespace allowed
            tabsize = parse_uint32(argv[++n], "tabsize");
          else
            usage = true;
          break;

        case 'T':                       // the text switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            istext = true;
          break;

        case 'u':                       // the unified diff switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else {
            format = Format::Edit;
            isunified = true;
          }
          break;

        case 'v':                       // the verbose switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            isverbose = true;
          break;

        case 'V':                       // the version switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            isversion = true;
          break;

        case 'w':                       // the word switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            isword = true;
          break;

        case 'X':                       // the skip affix trimming switch
          if (len > 2)                  // superfluous value specified
            usage = true;
          else
            isaffix = true;             // pass common affixes into Compare()
          break;

        case 'y':                       // the parallel switch (side-by-side)
          if (len > 2)                  // superfluous value specified
            usage = true;
          else {
            format = Format::Parallel;
            isparallel = true;
          }
          break;

        case 'Y':                       // the width switch (parallel layout)
          if (len > 2)                  // whitespace optional
            width = parse_uint32(&token[2], "width");
          else if (n + 1 < argc)        // whitespace allowed
            width = parse_uint32(argv[++n], "width");
          else
            usage = true;

          // require minimum parallel width
          if (width < MIN_PARALLEL_WIDTH) {
            auto message = std::format(
              "parallel width must be at least {}", MIN_PARALLEL_WIDTH);
            throw invalid_argument(message);
          }

          format = Format::Parallel;    // -Y implies -y
          isparallel = true;
          break;

        default:                        // switch unknown
          usage = true;
          break;
        }
      }
    }

    // Early-exit switches print their report and terminate without comparing.
    if (ishelp) {
      cout << usageSynopsis << '\n';
      exit(EXIT_SUCCESS);
    }

    if (isversion) {
      cout << Version::ToString();
      exit(EXIT_SUCCESS);
    }

    if (ishost) {
      cout << Host::ToString();
      exit(EXIT_SUCCESS);
    }

    if (iscorrespondence && isgapped)
      throw invalid_argument(
        "-C (correspondence) cannot be combined with -G (gapped alignment)");

    if (isgapped && (ignoreSpaceStandard || !runSymbols.empty()))
      throw invalid_argument(
        "-G (gapped alignment) cannot be combined with -b, -B, or -R, "
        "which condense input symbols, altering their spans");

    if (isquote && isfasta)
      throw invalid_argument(
        "-Q (quote) cannot be combined with -q <record_id>, -r <record_id>, "
        "or -F");

    if (ignoreSpaceUnicode && !istext)
      throw invalid_argument(
        "-B (ignore Unicode White_Space) requires text mode (-T, -F, or -Q)");

    if (!chainFilename.empty() && !isfasta)
      throw invalid_argument(
        "-c (chainfile) requires -F (FASTA), or -q/-r (which imply FASTA)");

    // The output-format switches are mutually exclusive.
    if ((isgapped && isparallel) ||
        (isgapped && isunified) ||
        (isparallel && isunified))
      throw invalid_argument(
        "-G (gapped alignment), -u (unified), and -y (parallel) "
        "are mutually exclusive");

    // -l reports only the LCS length, so no output format applies.
    if (islength) {
      if (isgapped)
        throw invalid_argument(
          "-l (length only) reports only the LCS length, so -G (gapped "
          "alignment) cannot be combined");
      if (isparallel)
        throw invalid_argument(
          "-l (length only) reports only the LCS length, so -y (parallel) "
          "cannot be combined");
      if (isunified)
        throw invalid_argument(
          "-l (length only) reports only the LCS length, so -u (unified) "
          "cannot be combined");
    }

    if (isunified) {
      if (iscorrespondence)
        throw invalid_argument(
          "-u (unified) cannot be combined with -C (correspondence)");
      if (istext)
        throw invalid_argument(
          "-u (unified) cannot be combined with -F (FASTA), -Q (quote), "
          "or -T (text mode)");
      if (isword)
        throw invalid_argument(
          "-u (unified) with -w (word mode) is not implemented");

      if (!isprefix)
        prefix = edit_context_affix;
      if (!issuffix)
        suffix = edit_context_affix;
    }

    if (n < argc)                       // parse filename1
      filename1 = argv[n++];
    else                                // filename1 is required
      usage = true;

    if (n < argc)                       // parse filename2
      filename2 = argv[n++];
    else                                // filename2 is required
      usage = true;

    if (n < argc)                       // superfluous argument specified
      usage = true;

    if (usage)                          // throw usage line if parse failed
      throw runtime_error(usageSynopsis);
  }

} // namespace cli
