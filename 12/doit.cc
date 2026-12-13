// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <string>
#include <vector>
#include <array>
#include <map>
#include <utility>
#include <algorithm>
#include <queue>
#include <optional>
#include <cassert>

using namespace std;

using coord = pair<int, int>;

coord operator+(coord const &xy1, coord const &xy2) {
  return {xy1.first + xy2.first, xy1.second + xy2.second};
}

coord operator-(coord const &xy1, coord const &xy2) {
  return {xy1.first - xy2.first, xy1.second - xy2.second};
}

// The key point of this is that:
// 1. The mundane levels all have four doors at the side midpoints.  I
//    can search those up front and save the door-to-door distances.
// 2. The rooms at higher recursion levels consist of collections of
//    subrooms arranged so that the only doors that connect to
//    anything are the midpoint doors in the midpoint subrooms.  That
//    is, the "only need to know four distances" property applies at
//    all levels.  This is obviously particular to the specific inputs
//    for this problem, however the solution here does check that it's
//    true at each level.

constexpr int num_doors = 4;

// Coordinate of door with the given index in a room of size n.  Door
// order is left, right, top (minimum y), bottom.
coord door(int index, int n) {
  assert(index < num_doors && n % 2 == 1);
  int mid = (n - 1) / 2;
  return vector<coord>{{0, mid}, {n - 1, mid}, {mid, 0}, {mid, n - 1}}[index];
}

// Directions and door indexes line up in the sense that coming _in_
// door(i) means moving in direction deltas[i].  That is, door(i) +
// deltas[i] should be a step into the room.
vector<coord> deltas{{+1, 0}, {-1, 0}, {0, +1}, {0, -1}};

// Reverse direction or door index
int flip(int d) { return d ^ 1; }

constexpr auto inf = size_t(-1);

// Distances from the ith door to the jth door (inf means no
// connection)
using dists = array<array<size_t, num_doors>, num_doors>;

// Default no-connection distances
dists none{{{0, inf, inf, inf},
            {inf, 0, inf, inf},
            {inf, inf, 0, inf},
            {inf, inf, inf, 0}}};

bool in_bounds(coord const &xy, int n) {
  return xy.first >= 0 && xy.second >= 0 && xy.first < n && xy.second < n;
}

// Compute door-to-door distances for a mundane room
dists mundane_level(vector<string> const &mundane) {
  assert(!mundane.empty() && mundane.size() == mundane.front().length());
  int n = mundane.size();
  auto at = [&](coord const &xy) {
    if (!in_bounds(xy, n))
      return '#';
    return mundane[xy.second][xy.first];
  };
  dists result;
  for (int i = 0; i < num_doors; ++i) {
    vector<vector<size_t>> dist(n, vector<size_t>(n, inf));
    auto dist_at = [&](coord const &xy) -> size_t & {
      return dist[xy.second][xy.first];
    };
    // Generic breadth-first search from door i
    auto start = door(i, n);
    assert(at(start) == '.');
    vector<coord> frontier{start};
    dist_at(start) = 0;
    int step = 1;
    while (!frontier.empty()) {
      vector<coord> next_frontier;
      for (auto const &xy : frontier)
        for (auto const &delta : deltas) {
          auto next = xy + delta;
          if (at(next) == '.' && dist_at(next) == inf) {
            dist_at(next) = step;
            next_frontier.push_back(next);
          }
        }
      swap(frontier, next_frontier);
      ++step;
    }
    for (int j = 0; j < num_doors; ++j)
      result[i][j] = dist_at(door(j, n));
  }
  return result;
}

// One room
struct room {
  // The recursive structure
  vector<string> recursive;
  // All door-to-door distances at the mundane level
  dists mundane;

  // Construct from cin
  room();

  // Find shortest paths at the given recursive level
  dists search(int num_recursive) const;
};

room::room() {
  auto read_grid = []() {
    vector<string> result;
    for (string line; getline(cin, line);) {
      if (line.empty() && result.empty())
        continue;
      if (line.empty())
        break;
      result.push_back(line);
      assert(result.back().length() == result.front().length());
    }
    return result;
  };
  recursive = read_grid();
  mundane = mundane_level(read_grid());
}

// All rooms, name => room
map<char, room> rooms;

void read() {
  for (string line; getline(cin, line);) {
    if (line.empty())
      continue;
    constexpr size_t pos = string("Room \"?\":").find('?');
    assert(pos < line.length());
    char name = line[pos];
    assert(!rooms.contains(name));
    rooms.emplace(name, room());
  }
}

// Find the distances for the connecte doors at the given room at the
// indicated recursive level, with caching of prior solutions
dists search(char name, int num_recursive) {
  static map<pair<char, int>, dists> cache;
  if (auto p = cache.find({name, num_recursive}); p != cache.end())
    // Already solved
    return p->second;
  return cache[{name, num_recursive}] = rooms.at(name).search(num_recursive);
}

dists room::search(int num_recursive) const {
  if (num_recursive == 0)
    // Base case
    return mundane;
  int n = recursive.size();
  assert(n % 2 == 1);
  int mid = (n - 1) / 2;
  // Collect distances for all subrooms
  vector<vector<dists>> expanded(n, vector<dists>(n));
  auto dist_at = [&](coord const &xy) -> dists & {
    return expanded[xy.second][xy.first];
  };
  auto at = [&](coord const &xy) { return recursive[xy.second][xy.first]; };
  for (int x = 0; x < n; ++x)
    for (int y = 0; y < n; ++y)
      dist_at({x, y}) = ::search(at({x, y}), num_recursive - 1);
  // Dijklmnopqrstra: search from the given door of the subroom at
  // start
  using state = pair<coord, int>;
  auto search1 = [&](coord const &start, int door) {
    using pq_element = pair<size_t, state>;
    map<state, size_t> visited;
    priority_queue<pq_element, vector<pq_element>,
                   decltype([](pq_element const &el1, pq_element const &el2) {
                     return el1.first > el2.first;
                   })>
        open;
    vector<pair<coord, size_t>> exited;
    auto visit = [&](state const &s, size_t dist) {
      auto p = visited.find(s);
      if (p == visited.end()) {
        visited.emplace(s, dist);
        open.push({dist, s});
      } else if (p->second > dist) {
        // This doesn't actually happen due to the character of the
        // recursive rooms, but whatevs...
        p->second = dist;
        open.push({dist, s});
      }
    };
    state s{start, door};
    visit(s, 0);
    while (!open.empty()) {
      auto [dist, s] = open.top();
      open.pop();
      auto const &[xy, in] = s;
      assert(in_bounds(xy, n));
      for (int out = 0; out < num_doors; ++out)
        if (out != in) {
          // See if it's possible to get to door out...
          auto to_out = dist_at(xy)[in][out];
          if (to_out != inf) {
            auto next = xy + deltas[flip(out)];
            if (!in_bounds(next, n))
              // Leaving the room (note that it's not guaranteed that
              // xy a midpoint subroom)
              exited.emplace_back(xy, dist + to_out);
            else
              // Have to go to the exiting door (to_out) and one more
              // step to the entering door of the next room!
              visit({next, flip(out)}, dist + to_out + 1);
          }
        }
    }
    return exited;
  };
  // Collect exits
  dists result = none;
  array<coord, num_doors> mid_doors;
  for (int i = 0; i < num_doors; ++i)
    mid_doors[i] = door(i, n);
  for (int in = 0; in < num_doors; ++in) {
    for (int i = 0; i < n; ++i) {
      auto enter = mid_doors[in];
      (enter.first == mid ? enter.first : enter.second) = i;
      for (auto const &[exit, dist] : search1(enter, in)) {
        optional<int> out;
        // Only leaving through a midpoint of a midpoint will set out,
        // so if something is wrong then the assert after the loop
        // will fail.
        for (int j = 0; j < num_doors; ++j)
          if (mid_doors[j] == exit)
            out = j;
        assert(out.has_value());
        result[in][*out] = dist;
      }
    }
  }
  return result;
}

void part1() {
  read();
  // Note that the problem description includes one extra recursion
  cout << search('T', 1 + 8)[0][1] << '\n';
}

void part2() { cout << "Deliver the Supplies\n"; }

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
