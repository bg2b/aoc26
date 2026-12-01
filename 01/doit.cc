// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <vector>
#include <map>
#include <algorithm>
#include <cassert>

using namespace std;

void solve(int sc) {
  map<int, int> ids;
  int id;
  while (cin >> id)
    ++ids[id];
  vector<pair<int, int>> counts;
  for (auto [id, count] : ids)
    counts.emplace_back(sc * count, id);
  sort(counts.begin(), counts.end());
  assert(counts.size() >= 3);
  cout << counts[0].second * counts[1].second * counts[2].second << '\n';
}

void part1() { solve(-1); }
void part2() { solve(+1); }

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
