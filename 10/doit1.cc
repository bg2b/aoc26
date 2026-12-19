// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit1 doit1.cc
// ./doit1 1 < input  # part 1
// ./doit1 2 < input  # part 2

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <queue>
#include <utility>
#include <cassert>

// Part 1 is just a simple breadth-first search.  Part 2 is naturally
// A*; the question is what's a good heuristic distance.  Just taking
// the maximum length shortest path over individual robots does work
// (I did that initially), and the time is not too bad.  But it's
// pretty clearly not the best approach.  The heuristic here is to use
// a reverse breadth-first search to build a table of shortest paths
// for broadcasts involving every _pair_ of robots.  The maximum of
// those distances over all pairs is a very good bound.  This handles
// the largest region directly (there are only two robots, and in this
// case the reverse pair search can cut off as soon as the robots'
// starting state is found).  The reverse search using broadcasts does
// have one small subtlety: there's not a unique prior state.

using namespace std;

using coord = pair<int, int>;
using uchar = unsigned char;

coord operator+(coord const &xy1, coord const &xy2) {
  return {xy1.first + xy2.first, xy1.second + xy2.second};
}

coord operator-(coord const &xy1, coord const &xy2) {
  return {xy1.first - xy2.first, xy1.second - xy2.second};
}

vector<coord> deltas{{{+1, 0}, {0, +1}, {-1, 0}, {0, -1}}};

// The regions are such that each robot is within its own isolated
// subregion with a single shelter, all the subregions are the same
// size, and the walls form a simple maze.  This means that shortest
// paths from each cell in the subregion to the shelter are unique and
// make a tree rooted at the shelter.
struct region {
  // The map ('.' and '#' only)
  vector<string> what;
  // Where robots start
  vector<coord> robots;
  // Where shelters are
  vector<coord> shelters;
  // Info about a square in some subregion
  struct square {
    // Length of shortest path to the shelter in the subregion (-1 for
    // crystals)
    int to_shelter{-1};
    // Index of square; the squares in a subregion are numbered
    // sequentially starting from 0 (-1 for crystals)
    int index{-1};
  };
  // Info about the paths within subregions, same shape as the map
  vector<vector<square>> paths;
  // Mappings from indexes to coordinates for each subregion
  vector<vector<coord>> coords;
  // Shortest path info for pairs of robots, constructed by search2
  vector<vector<int>> dist2s;
  // true => region ended with a blank line, so another should be read
  bool more{false};

  // Construct from cin (stop at blank line or EOF)
  region();

  // Accessing
  char at(coord const &xy) const { return what[xy.second][xy.first]; }

  // Length of shortest path to the shelter for a robot at xy
  int shortest_path(coord const &xy) const {
    return paths[xy.second][xy.first].to_shelter;
  }

  // Index of a path square
  int index_at(coord const &xy) const {
    return paths[xy.second][xy.first].index;
  }

  // Build shortest individual instruction paths to shelter from all
  // robot positions
  void search();

  // Build shortest broadcast paths to shelters for all positions of
  // two given robots.  Each call to search2 saves a table; the kth
  // search can be queried by shortest_broadcast_path(k, xy1, xy2).
  void search2(int robot1, int robot2);

  // Return the shortest broadcast path for a given position of two
  // robots
  int shortest_broadcast_path(int k, coord const &xy1, coord const &xy2) const;

  // Do a broadcast instruction to the robots at the given positions,
  // return new positions
  vector<coord> broadcast(vector<coord> const &xys, coord const &delta) const;

  // Return the shortest broadcast path for all robots to reach
  // shelter
  int shortest_broadcast_path();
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
  paths = vector<vector<square>>(what.size(),
                                 vector<square>(what.front().length()));
  auto path_at = [&](coord const &xy) -> square & {
    return paths[xy.second][xy.first];
  };
  for (auto const &shelter : shelters) {
    coords.emplace_back();
    auto &the_coords = coords.back();
    auto visit = [&](coord const &xy, int to_shelter) {
      auto &p = path_at(xy);
      if (p.to_shelter == -1) {
        p = {to_shelter, int(the_coords.size())};
        the_coords.push_back(xy);
      }
    };
    size_t next = 0;
    visit(shelter, 0);
    while (next < the_coords.size()) {
      auto xy = the_coords[next++];
      int to_shelter = path_at(xy).to_shelter;
      for (auto const &delta : deltas)
        if (auto step = xy + delta; at(step) == '.')
          visit(step, to_shelter + 1);
    }
    // Paths should form a simple tree rooted at the shelter, and all
    // subregions should be the same size
    assert(the_coords.size() == coords.front().size());
  }
}

void region::search2(int robot1, int robot2) {
  auto num_pos = coords[robot1].size();
  assert(num_pos == coords[robot2].size());
  auto index_at = [&](coord const &xy) {
    return paths[xy.second][xy.first].index;
  };
  // Shortest paths to all possible states, -1 = not reached
  dist2s.emplace_back(num_pos * num_pos, -1);
  auto &dist2 = dist2s.back();
  auto dist_at = [&](coord const &xy1, coord const &xy2) -> int & {
    return dist2[index_at(xy1) + num_pos * index_at(xy2)];
  };
  auto const &cutoff = dist_at(robots[robot1], robots[robot2]);
  vector<pair<coord, coord>> next_frontier;
  auto visit = [&](coord const &xy1, coord const &xy2, int to_shelters) {
    auto &d = dist_at(xy1, xy2);
    if (d == -1) {
      d = to_shelters;
      next_frontier.emplace_back(xy1, xy2);
    }
  };
  visit(shelters[robot1], shelters[robot2], 0);
  int to_shelters = 0;
  while (!next_frontier.empty()) {
    decltype(next_frontier) frontier;
    swap(frontier, next_frontier);
    ++to_shelters;
    for (auto const &[xy1, xy2] : frontier)
      for (auto const &delta : deltas) {
        // Prior positions that reach (xy1, xy2) in a broadcast step
        // in direction delta
        if (at(xy1 - delta) == '.' && at(xy2 - delta) == '.')
          visit(xy1 - delta, xy2 - delta, to_shelters);
        if (at(xy1 - delta) == '.' && at(xy2 + delta) == '#')
          visit(xy1 - delta, xy2, to_shelters);
        if (at(xy1 + delta) == '#' && at(xy2 - delta) == '.')
          visit(xy1, xy2 - delta, to_shelters);
      }
    if (robots.size() == 2 && cutoff != -1)
      break;
  }
}

int region::shortest_broadcast_path(int k, coord const &xy1,
                                    coord const &xy2) const {
  auto const &dist2 = dist2s[k];
  auto num_pos = coords.front().size();
  return dist2[index_at(xy1) + num_pos * index_at(xy2)];
}

vector<coord> region::broadcast(vector<coord> const &xys,
                                coord const &delta) const {
  vector<coord> result = xys;
  for (auto &xy : result)
    if (at(xy + delta) != '#')
      xy = xy + delta;
  return result;
}

int region::shortest_broadcast_path() {
  int const num_robots = robots.size();
  if (num_robots == 1)
    return shortest_path(robots[0]);
  // For the A* bound, take the maximum pairwise search2 results among
  // all pairs of robots
  for (int i1 = 0; i1 < num_robots; ++i1)
    for (int i2 = i1 + 1; i2 < num_robots; ++i2)
      search2(i1, i2);
  auto min_left = [&](vector<coord> const &xys) {
    int result = 0;
    int k = 0;
    for (int i1 = 0; i1 < num_robots; ++i1)
      for (int i2 = i1 + 1; i2 < num_robots; ++i2)
        result = max(result, shortest_broadcast_path(k++, xys[i1], xys[i2]));
    return result;
  };
  if (num_robots == 2)
    // Two robots already has the exact answer
    return min_left(robots);
  // A search state is a vector<coord> (one position for each robot or
  // shelter), but coordinates are limited (maximum width in my input
  // is 97).  Packing into an unsigned character lets me store the
  // states as strings, and in the standard library a short string
  // doesn't require a separate allocation.
  auto pack = [&](vector<coord> const &xys) {
    string result;
    for (auto const &xy : xys) {
      result.push_back(uchar(xy.first));
      result.push_back(uchar(xy.second));
    }
    return result;
  };
  auto unpack = [&](string const &s) {
    vector<coord> xys(s.length() / 2);
    for (size_t i = 0; i < s.length(); i += 2) {
      xys[i / 2].first = int(uchar(s[i]));
      xys[i / 2].second = int(uchar(s[i + 1]));
    }
    return xys;
  };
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
  // State xys is reached, record minimum number of steps, possibly
  // add to queue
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
  visit(robots, 0);
  while (true) {
    assert(!open.empty());
    auto [_, s] = open.top();
    open.pop();
    auto xys = unpack(s);
    int steps = visited.at(s);
    if (xys == shelters)
      // All robots reached shelter
      return steps;
    for (auto const &delta : deltas)
      if (auto next = broadcast(xys, delta); next != xys)
        visit(next, steps + 1);
  }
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
      reg_total += reg.shortest_path(robot);
    result *= reg_total;
  }
  cout << result << '\n';
}

void part2() {
  long result = 1;
  for (auto &reg : regions)
    result *= reg.shortest_broadcast_path();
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
