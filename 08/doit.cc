// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <string>
#include <cmath>
#include <cassert>

using namespace std;

string seed;
size_t start;
size_t length;

void read() {
  string _;
  cin >> _ >> seed;
  cin >> _ >> _ >> start;
  cin >> _ >> _ >> length;
}

char at(size_t i) {
  // Use 0-based position internally...
  --i;
  auto l = seed.length();
  if (i < l)
    // Base case
    return seed[i];
  // How many steps to get out to position i?  Length after k steps is
  // l + k * (k + 1) / 2.  Solve the quadratic, rounding down to be
  // sure of going a little under...
  size_t k((sqrt(1 + 4 * (i - l) * 2) - 1) / 2);
  while (i >= l + k * (k + 1) / 2)
    ++k;
  assert(i >= l + (k - 1) * k / 2);
  // The kth step covers positions [k, k + k) and reverses those onto
  // the end, filling in [l + (k - 1) * k / 2, l + k * (k + 1) / 2).
  // Where does i fall in this range?
  auto offset = i - (l + (k - 1) * k / 2);
  // Reverse
  offset = k - 1 - offset;
  // The desired character is at k - 1 + offset (k - 1 because of
  // 0-based...).  Convert back to 1-based for the recursion.
  return at(k + offset);
}

void part1() {
  for (size_t i = start; i < start + length; ++i)
    cout << at(i);
  cout << '\n';
}

void part2() {
  start += 100000000000000;
  part1();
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
