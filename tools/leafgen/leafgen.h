// leafgen - translates the game's short functions into C++ (sf3_leaf_gen.inc, included by
// src/hooks/sf3_leaf.cpp). See leafgen.cpp.
//
// The output is made from the game's own code, so it is never kept in git or shipped: our build
// writes it into generated/retail (the tool sf3_leafgen), and a release writes it on the player's
// PC from their disc (spectralforce3 --leafgen, run by the build kit).
#pragma once

#include <filesystem>
#include <string>

namespace sf3::leafgen {

struct Options {
  std::filesystem::path root;  // the repository's layout: generated/retail, labels/, src/
  std::filesystem::path pe;    // the retail default.xex, decoded (analysis/retail.pe)
  std::filesystem::path out;   // the .inc to write
  int max_size = 256;          // bytes: longer functions stay recompiled
  int max_lines = 200;         // a function with calls or a frame whose C++ is longer stays too
  bool plant = false;          // three deliberate mistakes, to test the self-test
  bool stats = false;          // print why the rest were left out
};

// Writes opts.out and prints a summary. Returns an error message, empty on success.
std::string Run(const Options& opts);

// The command line: leafgen --root <dir> --pe <file> --out <file> [--max-size N] [--max-lines N]
// [--plant] [--stats]. Returns the exit code.
int Main(int argc, char** argv);

}  // namespace sf3::leafgen
