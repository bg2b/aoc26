// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <queue>
#include <utility>
#include <cassert>

using namespace std;

using coord = pair<int, int>;
using uchar = unsigned char;

coord operator+(coord const &xy1, coord const &xy2) {
  return {xy1.first + xy2.first, xy1.second + xy2.second};
}

vector<coord> deltas{{{+1, 0}, {0, +1}, {-1, 0}, {0, -1}}};

struct region {
  // The map ('.' and '#' only)
  vector<string> what;
  // Where robots start
  vector<coord> robots;
  // Where shelters are
  vector<coord> shelters;
  // Minimum distances to the shelters, same shape as the map
  vector<vector<int>> to_shelters;
  // true => region ended with a blank line, so another should be read
  bool more{false};

  // Construct from cin (stop at blank line or EOF)
  region();

  // Accessing
  char at(coord const &xy) const { return what[xy.second][xy.first]; }
  int min_steps(coord const &xy) const { return to_shelters[xy.second][xy.first]; }

  // Search out the shortest distances from the shelters to everything
  // they can reach
  void search();

  // Do a broadcast instruction to the robots at the given positions,
  // return new positions
  vector<coord> broadcast(vector<coord> const &xys, coord const &delta) const;
};

region::region() {
  for (string line; getline(cin, line);) {
    if (line.empty()) {
      more = true;
      break;
    }
    auto find = [&](char c, vector<coord> &positions) {
      for (size_t pos = 0; (pos = line.find(c, pos)) != string::npos;) {
        positions.emplace_back(pos, what.size());
        line[pos] = '.';
      }
    };
    find('@', robots);
    find('S', shelters);
    what.push_back(line);
    assert(what.back().length() == what.front().length());
  }
  search();
}

void region::search() {
  to_shelters =
      vector<vector<int>>(what.size(), vector<int>(what.front().length(), -1));
  auto dist_at = [&](coord const &xy) -> int & {
    return to_shelters[xy.second][xy.first];
  };
  for (auto const &shelter : shelters) {
    int num_steps = 0;
    vector<coord> frontier{shelter};
    while (!frontier.empty()) {
      vector<coord> next_frontier;
      for (auto const &xy : frontier)
        dist_at(xy) = num_steps;
      for (auto const &xy : frontier)
        for (auto const &delta : deltas) {
          auto step = xy + delta;
          if (at(step) != '#' && dist_at(step) == -1)
            next_frontier.push_back(step);
        }
      swap(frontier, next_frontier);
      ++num_steps;
    }
  }
}

vector<coord> region::broadcast(vector<coord> const &xys,
                                coord const &delta) const {
  vector<coord> result = xys;
  for (auto &xy : result)
    if (at(xy + delta) != '#')
      xy = xy + delta;
  return result;
}

vector<region> regions;

void read() {
  do
    regions.emplace_back();
  while (regions.back().more);
}

void part1() {
  long result = 1;
  for (auto const &reg : regions) {
    int reg_total = 0;
    for (auto const &robot : reg.robots)
      reg_total += reg.min_steps(robot);
    result *= reg_total;
  }
  cout << result << '\n';
}

// Part 2 is generic A*, using minimum distance from the individual
// robots to their corresponding shelter as the bound.  This works,
// but it's a little on the slow side.  My naive thought for speeding
// it up was to do a bidirectional search.  However, that flops.  The
// problem is that while a forward move results in a unique next
// state, a backwards one does not.  Hence the average branching
// factor going backwards is much larger, and most of the generated
// states do not have the correlations that will be found during the
// forward search.

// A search state is a vector<coord> (one position for each robot or
// shelter), but coordinates are limited (maximum width in my input is
// 97).  Packing into an unsigned character lets me store the states
// as strings, and in the standard library a short string doesn't
// require a separate allocation.
string pack(vector<coord> const &xys) {
  string result;
  for (auto const &xy : xys) {
    result.push_back(uchar(xy.first));
    result.push_back(uchar(xy.second));
  }
  return result;
}

vector<coord> unpack(string const &s) {
  vector<coord> xys(s.length() / 2);
  for (size_t i = 0; i < s.length(); i += 2) {
    xys[i / 2].first = int(uchar(s[i]));
    xys[i / 2].second = int(uchar(s[i + 1]));
  }
  return xys;
}

int a_star(region const &reg) {
  // States => minimum distance
  unordered_map<string, int> visited;
  // Priority queue of states.  The top is the state with minimum A*
  // bound
  priority_queue<pair<int, string>, vector<pair<int, string>>,
                 decltype([](pair<int, string> const &p1,
                             pair<int, string> const &p2) {
                   return p1.first > p2.first;
                 })>
      open;
  // min_steps(xy) tells the minimum number of steps for the robot at
  // xy to get to its corresponding shelter.  The A* bound is the
  // maximum of this over all robots.
  auto min_left = [&](vector<coord> const &xys) {
    int result = 0;
    for (auto const &xy : xys)
      result = max(result, reg.min_steps(xy));
    return result;
  };
  // State xy is reached, record minimum number of steps, possibly add
  // to queue
  auto visit = [&](vector<coord> const &xys, int steps) {
    auto s = pack(xys);
    auto p = visited.find(s);
    if (p == visited.end()) {
      visited.emplace(s, steps);
      open.push({steps + min_left(xys), s});
    } else if (p->second > steps) {
      p->second = steps;
      open.push({steps + min_left(xys), s});
    }
  };
  // Starting state
  visit(reg.robots, 0);
  while (true) {
    assert(!open.empty());
    auto [_, s] = open.top();
    open.pop();
    auto xys = unpack(s);
    int steps = visited.at(s);
    if (xys == reg.shelters)
      // All robots reached shelter
      return steps;
    for (auto const &delta : deltas)
      if (auto next = reg.broadcast(xys, delta); next != xys)
        visit(next, steps + 1);
  }
}

void part2() {
  long result = 1;
  for (auto const &reg : regions)
    result *= a_star(reg);
  cout << result << '\n';
}

int main(int argc, char **argv) {
  if (argc != 2) {
    cerr << "usage: " << argv[0] << " partnum < input\n";
    exit(1);
  }
  read();
  if (*argv[1] == '1')
    part1();
  else
    part2();
  return 0;
}
