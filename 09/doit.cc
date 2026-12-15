// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <string>
#include <vector>
#include <array>
#include <functional>
#include <algorithm>
#include <utility>
#include <cassert>

// This one was really fun, one of the best puzzles of all time!

using namespace std;

using coord = pair<int, int>;

coord operator+(coord const &xy1, coord const &xy2) {
  return {xy1.first + xy2.first, xy1.second + xy2.second};
}

coord operator-(coord const &xy) { return {-xy.first, -xy.second}; }

constexpr array<coord, 4> deltas{{{+1, 0}, {0, +1}, {-1, 0}, {0, -1}}};
constexpr int num_dirs = deltas.size();

struct join {
  // This tile...
  char tile;
  // ...joins these two directions
  int dirs[2];
  coord link(int i) const { return deltas[dirs[i]]; }
};

constexpr array<join, 6> joins{{{'|', {1, 3}},
                                {'-', {0, 2}},
                                {'F', {0, 1}},
                                {'7', {1, 2}},
                                {'L', {0, 3}},
                                {'J', {2, 3}}}};

string &sorted(string &s) {
  sort(s.begin(), s.end());
  return s;
}

// All tiles in sorted order
string const all_tiles = [] {
  string result;
  for (auto const &j : joins)
    result.push_back(j.tile);
  return sorted(result);
}();

// Constraints collect the possible relationships between an unknown
// tile ('.') and possible adjacent tiles in a given direction.
struct constraint {
  // If the tile in this direction...
  int dir;
  // ...is one of these (sorted order)...
  string when;
  // ...then this tile must be one of these (sorted order).
  string then;
};

// Build all the inference rules
vector<constraint> const infer = [] {
  vector<constraint> result;
  for (int dir = 0; dir < num_dirs; ++dir) {
    auto delta = deltas[dir];
    // Positive constraint: if the thing in the direction of delta
    // joins to -delta, then this thing must join in the direction of
    // delta.
    // Negative constraint: if the thing in the direction of delta
    // does not join to -delta, then this thing cannot join in the
    // direction of delta.
    constraint positive{dir};
    constraint negative{dir, "#"};
    for (auto const &j : joins) {
      if (j.link(0) == -delta || j.link(1) == -delta)
        positive.when.push_back(j.tile);
      else
        negative.when.push_back(j.tile);
      if (j.link(0) == delta || j.link(1) == delta)
        positive.then.push_back(j.tile);
      else
        negative.then.push_back(j.tile);
    }
    sorted(positive.when);
    sorted(positive.then);
    sorted(negative.when);
    sorted(negative.then);
    result.push_back(positive);
    result.push_back(negative);
  }
  return result;
}();

// Standard union/find but with a coordinate-focused wrapper
struct union_find {
  // Width of grid
  int w;
  // Parent and rank
  vector<pair<int, int>> forest;

  union_find(int w_, int h);

  int index(coord const &xy) const { return xy.first + w * xy.second; }

  int find(coord const &xy);
  void onion(coord const &xy1, coord const &xy2);

  bool is_singleton(coord const &xy) { return forest[find(xy)].second == 0; }
};

union_find::union_find(int w_, int h) : w(w_) {
  forest.reserve(w * h);
  for (int i = 0; i < w * h; ++i)
    forest.emplace_back(i, 0);
}

int union_find::find(coord const &xy) {
  int root = index(xy);
  int i = root;
  while (forest[root].first != root)
    root = forest[root].first;
  while (forest[i].first != root) {
    int parent = forest[i].first;
    forest[i].first = root;
    i = parent;
  }
  return root;
}

void union_find::onion(coord const &xy1, coord const &xy2) {
  int i = find(xy1);
  int j = find(xy2);
  if (forest[i].second < forest[j].second)
    swap(i, j);
  forest[j].first = i;
  if (forest[i].second == forest[j].second)
    ++forest[i].second;
}

// The mainboard
struct board {
  // Size
  int w, h;
  // The current board layout
  vector<string> traces;

  // Construct from cin
  board();

  // Accessing and updating
  bool in_range(coord const &xy) const {
    return xy.first >= 0 && xy.second >= 0 && xy.first < w && xy.second < h;
  }
  char at(coord const &xy) const;
  void set(coord const &xy, char c);

  // Default dummy functions for extended deductions
  using prune_fn = function<string(coord const &, string const &)>;
  using assign_fn = function<void(coord const &, char)>;
  static constexpr auto no_prune = [](coord const &, string const &s) { return s; };
  static constexpr auto no_assign = [](coord const &, char) {};

  // Use the two-direction constraints to figure out whatever can be
  // figured out.  The optional pruning and assigning functions are
  // called to augment the deductions.  prune(xy, s) takes the
  // possibilities left after the simple deductions are done and
  // returns a smaller set if anything further can be deduced about
  // the position xy.  assign(xy, tile) is called when an assignment
  // is made.  Returns the number of unassigned tiles.
  int deduce(prune_fn const &prune = no_prune,
             assign_fn const &assign = no_assign);

  // Try to figure out the complete single-circuit routing, return
  // true if successful.
  bool single_circuit();

  // How long would it take to print the traces?
  long print_time() const;
};

board::board() {
  for (string line; getline(cin, line);) {
    traces.push_back(line);
    assert(traces.back().length() == traces.front().length());
  }
  assert(!traces.empty());
  w = traces.front().length();
  h = traces.size();
}

char board::at(coord const &xy) const {
  if (!in_range(xy))
    return '#';
  return traces[xy.second][xy.first];
}

void board::set(coord const &xy, char c) {
  assert(in_range(xy));
  traces[xy.second][xy.first] = c;
}

// s1 and s2 are strings in sorted order with unique characters.
// Remove any characters from s1 that are not in s2.
void intersect(string &s1, string const &s2) {
  size_t i1 = 0, i2 = 0, p = 0;
  while (i1 < s1.size() && i2 < s2.size())
    if (s1[i1] < s2[i2])
      ++i1;
    else if (s2[i2] < s1[i1])
      ++i2;
    else {
      s1[p++] = s1[i1++];
      ++i2;
    }
  s1.resize(p);
}

int board::deduce(prune_fn const &prune, assign_fn const &assign) {
  // Find everything that's undetermined
  int num_remaining = 0;
  vector<coord> to_check;
  for (int x = 0; x < w; ++x)
    for (int y = 0; y < h; ++y)
      if (at({x, y}) == '.') {
        to_check.emplace_back(x, y);
        ++num_remaining;
      }
  // Do repeated inferences.  When an inference for a tile is made,
  // neighboring tiles are rechecked.
  while (!to_check.empty()) {
    vector<coord> inferred;
    for (auto const &xy : to_check) {
      assert(at(xy) == '.');
      array<char, num_dirs> neighbors;
      for (int dir = 0; dir < num_dirs; ++dir)
        neighbors[dir] = at(xy + deltas[dir]);
      auto possible = all_tiles;
      for (auto const &c : infer)
        if (c.when.find(neighbors[c.dir]) != string::npos)
          // Constraint applies
          intersect(possible, c.then);
      if (possible.length() > 1)
        // Simple inference cannot determine this tile, toss it to the
        // extended pruning
        possible = prune(xy, possible);
      if (possible.length() == 1) {
        // Inference made
        set(xy, possible[0]);
        assign(xy, possible[0]);
        inferred.push_back(xy);
        --num_remaining;
      }
    }
    // Recheck things around the last list of inferences
    vector<coord> next;
    for (auto const &xy : inferred)
      for (auto const &delta : deltas)
        if (at(xy + delta) == '.')
          next.push_back(xy + delta);
    sort(next.begin(), next.end());
    next.erase(unique(next.begin(), next.end()), next.end());
    swap(to_check, next);
  }
  return num_remaining;
}

bool board::single_circuit() {
  // Initial simple pass
  int num_remaining = deduce();
  // Now for the more complicated inferences...  Consider the first
  // example after all the simple deductions have been made:
  //   F-7#F7
  //   L...Xy
  //   F..JF.
  //   L..7..
  //   F.....
  //   L-J#LJ
  // X above marks one unfilled tile that the simple inferences cannot
  // deduce, and y is also unknown.  Simple deductions conclude that a
  // | is not possible for X (because of the F below), but that either
  // an L or a J could work.  However, because of the F above X, and
  // the 7 to the right of that, it's guaranteed that the X cannot be
  // L.  If it were, then y would have to be J, which then forms a
  // closed cycle, violating the single-circuit property.
  //
  // I can automate this type of reasoning by building up connection
  // information via a union/find and using that to make extended
  // inferences.  Adjacent locations are unioned when they are
  // guaranteed to be connected, and **this includes locations that
  // are unconstrained**.  In the example above, the tiles of the top
  // right F7 are also unioned with the locations of the X and the y.
  //
  // When simple inference checks X and concludes that it could be
  // either L or J, it calls the extended inference prune below.
  // Prune goes through the possibilities.  Considering L, it checks
  // whether F above and the unknown at y to the right are in the same
  // set.  Since they are, it knows that L won't work (it would make a
  // closed cycle, as argued above).  That leaves just J, which is
  // indeed the correct inference.
  //
  // These extended inferences turn out to be very powerful (and
  // obviously the input is designed so that in fact only this kind of
  // reasoning is required).  The one minor wrinkle is that multiple
  // sweeps may be needed.  That's because in contrast to the usual
  // two-direction inference, the union/find brings in non-local
  // information.  When extended inference determines something, that
  // new constraint can determine something else in a faraway area,
  // but deduce() may have already checked that area and moved on.
  union_find uf(w, h);
  array<join const *, 11> js;
  js.fill(nullptr);
  for (auto const &j : joins) {
    assert(js[j.tile % js.size()] == nullptr);
    js[j.tile % js.size()] = &j;
  }
  auto get_join = [&](char c) { return js[c % js.size()]; };
  auto update = [&](coord const &xy, char tile) {
    auto j = get_join(tile);
    uf.onion(xy, xy + deltas[j->dirs[0]]);
    uf.onion(xy, xy + deltas[j->dirs[1]]);
  };
  for (int x = 0; x < w; ++x)
    for (int y = 0; y < h; ++y) {
      coord xy{x, y};
      if (auto thing = at(xy); thing != '#' && thing != '.')
        update(xy, thing);
    }
  auto prune = [&](coord const &xy, string const &possibilities) {
    if (uf.is_singleton(xy))
      // No way to deduce anything about an isolated tile
      return possibilities;
    string result;
    for (auto tile : possibilities) {
      auto const &j = *get_join(tile);
      auto xy1 = xy + deltas[j.dirs[0]];
      auto xy2 = xy + deltas[j.dirs[1]];
      if (uf.find(xy1) != uf.find(xy2))
        // Cannot rule this out
        result.push_back(tile);
    }
    return result;
  };
  // Make deduction sweeps while progress is being made
  int last_remaining;
  do {
    last_remaining = num_remaining;
    num_remaining = deduce(prune, update);
  } while (num_remaining > 0 && num_remaining != last_remaining);
  return num_remaining == 0;
}

long board::print_time() const {
  long total = 0;
  for (int x = 0; x < w; ++x)
    for (int y = 0; y < h; ++y) {
      static string things{"#.|-F7LJ"};
      static int base[]{0, 0, 2, 3, 5, 7, 11, 13};
      auto pos = things.find(at({x, y}));
      assert(pos != string::npos);
      long position_factor = 1 + 1000 * x + y;
      total += base[pos] * position_factor;
    }
  return total;
}

board brd;

void part1() {
  brd.deduce();
  cout << brd.print_time() << '\n';
}

void part2() {
  auto routed = brd.single_circuit();
  assert(routed);
  cout << brd.print_time() << '\n';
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
