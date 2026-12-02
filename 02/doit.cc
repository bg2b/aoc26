// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <string>
#include <algorithm>
#include <cassert>

using namespace std;

static constexpr string pattern = "roygbv";

string read() {
  string program;
  cin >> program;
  for (auto &instr : program) {
    auto pos = pattern.find(instr);
    assert(pos != string::npos);
    instr = char(pos);
  }
  return program;
}

int run(string const &program) {
  auto steps = [](char current, char instr) {
    return (current < instr ? 0 : pattern.length()) + instr - current;
  };
  char current = 0;
  int total = 0;
  for (char instr : program) {
    total += steps(current, instr);
    current = instr;
  }
  return total;
}

void part1() { cout << run(read()) << '\n'; }

void part2() {
  // Once a particular instruction is chosen, it should be repeated
  // until there aren't any more, since each duplicate goes the
  // maximum distance.  Hence I can just reduce to the case where
  // every instruction appears once or not at all.
  auto program = read();
  auto total_instrs = program.length();
  sort(program.begin(), program.end());
  program.erase(unique(program.begin(), program.end()), program.end());
  // Maximum distance repeated steps
  int repeats = (total_instrs - program.length()) * pattern.length();
  // For the remaining instructions, best is to go in reverse order
  // _except_ the 0 instruction (if there is one) should be first.
  reverse(program.begin(), program.end());
  if (program.back() == '\0') {
    program.pop_back();
    // Include the 0 instruction in the repeats
    repeats += pattern.length();
  }
  cout << run(program) + repeats << '\n';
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
