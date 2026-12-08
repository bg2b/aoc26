// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <utility>
#include <map>
#include <algorithm>
#include <cmath>
#include <cassert>

using namespace std;

using coord = pair<double, double>;

coord operator+(coord const &xy1, coord const &xy2) {
  return {xy1.first + xy2.first, xy1.second + xy2.second};
}

coord operator*(double sc, coord const &xy) {
  return {sc * xy.first, sc * xy.second};
}

coord operator/(coord const &xy, double sc) {
  return {xy.first / sc, xy.second / sc};
}

// Indexes of location IDs
map<string, int> indexes;

int find(string const &id) {
  return indexes.emplace(id, indexes.size()).first->second;
}

// A scaling times the location corresponding to an index
struct term {
  double sc;
  int index;
};

struct equation {
  // Sum of scaling * location[index] ...
  vector<term> terms;
  // ... equals this
  coord rhs{0.0, 0.0};

  equation(string const &what) { terms.emplace_back(1.0, find(what)); }

  // Divide by the given factor
  void divide_by(double sc);
  // Add a given multiple of another equation
  void add(double sc, equation const &eq);

  // Eliminate the first term of eq1
  void eliminate(equation const &eq1);
};

void equation::divide_by(double sc) {
  for (auto &tm : terms)
    tm.sc /= sc;
  rhs = rhs / sc;
}

void equation::add(double sc, equation const &eq) {
  for (auto &tm : eq.terms)
    terms.emplace_back(sc * tm.sc, tm.index);
  // Collect matching terms
  stable_sort(terms.begin(), terms.end(), [](term const &tm1, term const &tm2) {
    return tm1.index < tm2.index;
  });
  // Cancel
  vector<term> new_terms;
  for (auto const &tm : terms)
    if (new_terms.empty() || new_terms.back().index != tm.index)
      new_terms.push_back(tm);
    else if (fabs(new_terms.back().sc += tm.sc) < 1e-12)
      // This actually works with == 0.0, but I'm not 100% convinced
      // that roundoff never happens
      new_terms.pop_back();
  swap(terms, new_terms);
  rhs = rhs + sc * eq.rhs;
}

void equation::eliminate(equation const &eq1) {
  auto const &tm1 = eq1.terms[0];
  assert(tm1.sc == 1.0);
  auto i = terms.begin();
  while (i != terms.end() && i->index != tm1.index)
    ++i;
  if (i == terms.end())
    // Not dependent on tm1.index
    return;
  add(-i->sc, eq1);
  // Make sure the elimination didn't leave anything behind
  assert(!any_of(terms.begin(), terms.end(),
                 [=](term const &tm) { return tm.index == tm1.index; }));
}

vector<equation> constraints;

void read() {
  for (string line; getline(cin, line);) {
    stringstream ss(line);
    string what, is, type;
    ss >> what >> is >> type;
    auto &eq = constraints.emplace_back(what);
    auto read_coord = [&](stringstream &css) {
      char comma;
      css >> eq.rhs.first >> comma >> eq.rhs.second;
      assert(comma == ',');
    };
    if (type == "at")
      read_coord(ss);
    else if (type == "between") {
      string what1, _and, what2;
      ss >> what1 >> _and >> what2;
      assert(_and == "and");
      eq.terms.emplace_back(-0.5, find(what1));
      eq.terms.emplace_back(-0.5, find(what2));
    } else {
      stringstream css(type);
      read_coord(css);
      string from, what1;
      ss >> from >> what1;
      assert(from == "from");
      eq.terms.emplace_back(-1.0, find(what1));
    }
  }
}

void solve(string const &what) {
  // Sort simpler constraints to the front
  stable_sort(constraints.begin(), constraints.end(),
              [](equation const &eq1, equation const &eq2) {
                return eq1.terms.size() < eq2.terms.size();
              });
  // Gaussian elimination
  for (size_t i = 0; i < constraints.size(); ++i) {
    auto &eq = constraints[i];
    // I'm assuming there are no duplicated equations
    assert(!eq.terms.empty());
    // Solve for the term with largest magnitude scaling
    stable_sort(eq.terms.begin(), eq.terms.end(),
                [](term const &tm1, term const &tm2) {
                  return fabs(tm1.sc) > fabs(tm2.sc);
                });
    eq.divide_by(eq.terms[0].sc);
    for (size_t j = i + 1; j < constraints.size(); ++j)
      constraints[j].eliminate(eq);
  }
  // Anything that's unconstrained will get {0, 0}
  vector<coord> pos(indexes.size(), {0.0, 0.0});
  // Back substitute
  for (size_t i = constraints.size(); i-- > 0;) {
    auto &eq = constraints[i];
    assert(!eq.terms.empty());
    auto [sc, index] = eq.terms[0];
    assert(sc == 1.0);
    pos[index] = eq.rhs;
    for (size_t j = 1; j < eq.terms.size(); ++j) {
      auto [sc1, index1] = eq.terms[j];
      pos[index] = pos[index] + -sc1 * pos[index1];
    }
  }
  auto const &c = pos[indexes.at(what)];
  cout << c.first << ',' << c.second << '\n';
}

void part1() { solve("SHOVEL"); }
void part2() { solve("X"); }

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
