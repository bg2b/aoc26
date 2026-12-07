// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <utility>
#include <algorithm>
#include <optional>
#include <cmath>
#include <cassert>

using namespace std;

// There are apparently lots of ways to approach this one.  Part 1 is
// straightforward, but not all approaches extend nicely to part 2.
// (I did an initial outside-in peeling sort of thing for part 1, but
// threw it away entirely.)
//
// The approach here is to assign coordinates up front, starting with
// (0, 0) for a random corner.  The middle of the square is always at
// (sz/2, sz/2); that suffices for part 1.  For part 2, I just iterate
// over the transforms that could map between the initially assigned
// coordinates and the desired coordinates for 1, 2, and 3.  Then
// after finding the right mapping, apply it to 2026.

using coord = pair<int, int>;

coord operator+(coord const &xy1, coord const &xy2) {
  return {xy1.first + xy2.first, xy1.second + xy2.second};
}

coord operator-(coord const &xy1, coord const &xy2) {
  return {xy1.first - xy2.first, xy1.second - xy2.second};
}

coord rot(coord xy, int times) {
  for (int i = 0; i < times; ++i)
    xy = {-xy.second, xy.first};
  return xy;
}

coord flip(coord const &xy, int xsc) { return {xsc * xy.first, xy.second}; }

coord max(coord const &xy1, coord const &xy2) {
  return {max(xy1.first, xy2.first), max(xy1.second, xy2.second)};
}

// Light IDs are random; light indexes are sequential starting from 0

struct light {
  // ID and index of this light
  int id;
  int index;
  // Adjacent lights (indexes)
  vector<int> links;
  // Position
  optional<coord> xy;

  light(int id_, int index_) : id(id_), index(index_) {}
};

struct lights {
  // Map from light IDs to light indexes
  map<int, int> id_to_index;
  // All lights by index
  vector<light> by_index;
  // Side length of the square grid
  int sz;

  // Find (or create) the light with the given id
  light &find(int id);
  // Return the light with the given index
  light &get(int index) { return by_index[index]; }
  // Record that lights with id1 and id2 are adjacent
  void link(int id1, int id2);

  // Find a guaranteed-existing light with the given id
  light const &l(int id) const { return by_index[id_to_index.at(id)]; }

  // Construct from cin
  lights();

  // Does the light with a given index have coordinates yet?
  bool has_coords(int index) { return get(index).xy.has_value(); }
  // Assign consistent coordinates to all lights
  void orient();
};

light &lights::find(int id) {
  if (auto p = id_to_index.find(id); p != id_to_index.end())
    return get(p->second);
  int index = by_index.size();
  id_to_index.emplace(id, index);
  by_index.emplace_back(id, index);
  return get(index);
}

void lights::link(int id1, int id2) {
  // Careful, find can expand the by_index vector
  int index1 = find(id1).index;
  int index2 = find(id2).index;
  get(index1).links.push_back(index2);
  get(index2).links.push_back(index1);
}

lights::lights() {
  for (string line; cin >> line;) {
    stringstream ss(line);
    int id1, id2;
    ss >> id1;
    for (char sep; ss >> sep >> id2;) {
      assert(sep == '-' || sep == ',');
      link(id1, id2);
    }
  }
  int n = by_index.size();
  sz = int(sqrt(n));
  // Grid must be an odd-sized square
  assert(sz % 2 == 1 && n == sz * sz);
  orient();
}

// Coordinate assignment is done by starting at a random corner and
// then doing a breadth-first search by levels.  The kth level
// consists of lights whose Manhattan distance from the corner is k.
// To assign coordinates at the next level, any light that has two
// predecessors gets coordinate from the max (elementwise) of the
// predecessors.  A light with one predecessor at (k, 0) or (0, k) has
// the same form of coordinate, but with k+1.
// +-----------+
// |           |
// |           |
// |\          |
// |#\    _    |   # = lights with coordinates assigned
// |##\   /|   |   \ = current frontier (level k)
// |###\ /     |   arrow = search direction
// |####\      |
// |#####\     |
// |######\    |
// |#######\   |
// +-----------+
// ^
// starting corner (0, 0)
void lights::orient() {
  // Find index of a corner
  optional<int> corner;
  for (auto &l : by_index)
    if (l.links.size() == 2) {
      corner = l.index;
      break;
    }
  assert(corner.has_value());
  get(*corner).xy = {0, 0};
  if (sz == 1)
    return;
  // Assign coords for both adjacent lights
  int xindex = get(*corner).links[0];
  int yindex = get(*corner).links[1];
  get(xindex).xy = {1, 0};
  get(yindex).xy = {0, 1};
  vector<int> frontier{xindex, yindex};
  vector<pair<int, int>> next;
  while (!frontier.empty()) {
    // Collect successors of frontier lights
    next.clear();
    for (int index : frontier)
      for (int nbr_index : get(index).links)
        if (!has_coords(nbr_index))
          next.emplace_back(nbr_index, index);
    sort(next.begin(), next.end());
    // Assign successor coordinates as detailed above
    frontier.clear();
    for (size_t i = 0; i < next.size();) {
      auto [index, prev_index] = next[i];
      frontier.push_back(index);
      auto &l = get(index);
      l.xy = *get(prev_index).xy;
      if (i + 1 < next.size() && index == next[i + 1].first) {
        // Two predecessors
        l.xy = max(*l.xy, *get(next[i + 1].second).xy);
        i += 2;
      } else {
        // One predecessor
        ++(l.xy->second == 0 ? l.xy->first : l.xy->second);
        ++i;
      }
    }
  }
}

lights grid;

void part1() {
  coord middle{grid.sz / 2, grid.sz / 2};
  for (auto &l : grid.by_index)
    if (*l.xy == middle)
      cout << l.id << '\n';
}

void part2() {
  // Originally assigned coordinates
  auto one = *grid.l(1).xy;
  auto two = *grid.l(2).xy;
  auto three = *grid.l(3).xy;
  // Desired (p = primed) coordinates
  coord const one_p{47, 30};
  coord const two_p{29, 59};
  coord const three_p{56, 35};
  // General transform
  auto xform = [&](coord const &xy, int rots, int xsc) {
    return flip(rot(xy - one, rots), xsc) + one_p;
  };
  // Possible coordinate transforms are four rotations and maybe a
  // flip, with a shift determined by one and one_p.  Find the one
  // that makes two and three map to two_p and three_p.
  optional<coord> _2026;
  for (int rots = 0; rots < 4; ++rots)
    for (int xsc : {+1, -1}) {
      assert(xform(one, rots, xsc) == one_p);
      if (xform(two, rots, xsc) == two_p && xform(three, rots, xsc) == three_p)
        _2026 = xform(*grid.l(2026).xy, rots, xsc);
    }
  assert(_2026.has_value());
  cout << _2026->first << ',' << _2026->second << '\n';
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
