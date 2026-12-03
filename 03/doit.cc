// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <utility>
#include <set>
#include <cassert>

using namespace std;

set<pair<int, int>> read() {
  set<pair<int, int>> result;
  int r = 0;
  string line;
  while (getline(cin, line)) {
    for (size_t c = 0; c < line.length(); ++c)
      if (line[c] == '#')
        result.emplace(r, c);
    ++r;
  }
  return result;
}

// Idea: pick a canonical corner of the square (corner1 loop), find a
// possible second corner (corner2 loop), check for trees at the
// remaining two positions.
void solve(bool diagonal) {
  auto ts = read();
  int num_sq = 0;
  for (auto corner1 = ts.begin(); corner1 != ts.end(); ++corner1) {
    auto [r1, c1] = *corner1;
    for (auto corner2 = next(corner1); corner2 != ts.end(); ++corner2) {
      auto [r2, c2] = *corner2;
      assert(r2 >= r1);
      if (!diagonal && r1 != r2)
        // Only check the same row in the normal case
        break;
      if (diagonal && c2 <= c1)
        // Only check the topmost corner and right-directed edge
        continue;
      int dr = r2 - r1;
      int dc = c2 - c1;
      assert(dr >= 0 && dc > 0);
      // The 1 => 2 side rotated by 90 degrees gives the other
      // corners, e.g., dr = 1, dc = 3
      //      |<- dc ->|
      //   .  1  .  .  .    1 = (r1, c1)
      //   .  .  .  .  2    2 = (r2, c2) = (r1 + dr, c1 + dc)
      //   .  .  .  .  .
      //   3  .  .  .  .    3 = (r1 + dc, c1 - dr)
      //   .  .  .  4  .    4 = (r2 + dc, c2 - dr)
      if (ts.contains({r1 + dc, c1 - dr}) && ts.contains({r2 + dc, c2 - dr}))
        ++num_sq;
    }
  }
  cout << num_sq << '\n';
}

void part1() { solve(false); }
void part2() { solve(true); }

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
