// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <string>
#include <cassert>

using namespace std;

int min_instructions(string const &colors) {
  assert(!colors.empty());
  for (size_t len = 1; len < colors.length(); ++len) {
    // Initially match the first len colors
    string to_print(colors.begin(), colors.end() + len);
    bool mismatch = false;
    for (size_t i = len; i < colors.length() && !mismatch; ++i) {
      auto &pos = to_print[i % len];
      // Check for mismatches and add constraints
      if (pos == '?')
        pos = colors[i];
      else if (colors[i] != '?')
        mismatch = pos != colors[i];
    }
    if (!mismatch)
      return len;
  }
  // No compression possible
  return colors.length();
};

void part1() {
  int total = 0;
  string colors;
  while (getline(cin, colors))
    total += min_instructions(colors);
  cout << total << '\n';
}

void part2() {
  string colors;
  string line;
  while (getline(cin, line))
    colors += line;
  cout << min_instructions(colors) << '\n';
}

int main(int argc, char **argv) {
  if (argc != 2) {
    cerr << "usage: " << argv[0] << " partnum < input\n";
    exit(1);
  }
  if (*argv[1] == '1')
    part1();
  else
    part2();
  return 0;
}
