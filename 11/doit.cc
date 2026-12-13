// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>
#include <cassert>

using namespace std;

// nums represent a disjoint group of ranges.  Note that ranges are
// [start, end] instead of the usual [start, end), since it seems a
// little clearer when inspecting data.  Because of this, "disjoint"
// means there should be a gap of at least 1 between elements, so
// something like [1,2] [3,5] is not OK (should be [1,5]).
using nums = vector<pair<long, long>>;

// Sort the ranges in ns, combine as much as possible, return the
// modified ns.
nums &normalize(nums &ns) {
  sort(ns.begin(), ns.end());
  // Range being updated
  size_t update = 0;
  // Note that ns cannot grow during this loop
  for (auto [start, end] : ns) {
    assert(start <= end);
    if (ns[update].second + 1 >= start)
      // [start, end] overlaps with ns[update], possibly extend end
      ns[update].second = max(ns[update].second, end);
    else
      // Start a new interval
      ns[++update] = {start, end};
  }
  // Drop junk at the end after combining
  ns.resize(update + 1);
  return ns;
}

// How many numbers does ns represent?
long count(nums const &ns) {
  long result = 0;
  for (auto [start, end] : ns)
    result += end - start + 1;
  return result;
}

struct instruction {
  // +/- 1, scaling of acc
  int sc{+1};
  // Amount to add
  long amount;
  // Conditional is acc < threshold
  long threshold{0};
  // Enabling for conditional, exec on <, exec on >=
  bool enabled[2]{true, true};

  // Forward execution
  long execute(long acc) const;
  // Reverse execution, find the nums that can produce ns
  nums reverse(nums const &ns) const;
};

long instruction::execute(long acc) const {
  if (!enabled[acc < threshold ? 0 : 1])
    return acc;
  return sc * acc + amount;
}

nums instruction::reverse(nums const &ns) const {
  nums result;
  auto process1 = [&](long start, long end) {
    // What maps to the range when the instruction executes?
    long prev_start = sc * (start - amount);
    long prev_end = sc * (end - amount);
    if (prev_start > prev_end)
      swap(prev_start, prev_end);
    if (enabled[0] && enabled[1])
      // Unconditional execution
      result.emplace_back(prev_start, prev_end);
    else {
      // If the instruction wasn't executed...
      if (!enabled[0] && start < threshold)
        result.emplace_back(start, min(end, threshold - 1));
      if (!enabled[1] && end >= threshold)
        result.emplace_back(max(start, threshold), end);
      // If the instruction was executed...
      if (enabled[0] && prev_start < threshold)
        result.emplace_back(prev_start, min(prev_end, threshold - 1));
      if (enabled[1] && prev_end >= threshold)
        result.emplace_back(max(prev_start, threshold), prev_end);
    }
  };
  for (auto [start, end] : ns)
    process1(start, end);
  return normalize(result);
}

vector<instruction> program;

void read() {
  for (string line; getline(cin, line);) {
    instruction &instr = program.emplace_back();
    stringstream ss(line);
    vector<string> tokens;
    for (string token; ss >> token;)
      tokens.push_back(token);
    assert(tokens[0] == "acc" && tokens[1] == "=");
    if (tokens[2] == "acc") {
      assert(tokens[3] == "+");
      instr.amount = stol(tokens[4]);
    } else {
      instr.sc = -1;
      instr.amount = stol(tokens[2]);
      assert(tokens[3] == "-" && tokens[4] == "acc");
    }
    if (tokens.size() == 9) {
      assert(tokens[5] == "if" && tokens[6] == "acc");
      instr.threshold = stol(tokens[8]);
      instr.enabled[1] = false;
      if (tokens[7] == ">") {
        ++instr.threshold;
        swap(instr.enabled[0], instr.enabled[1]);
      }
    }
  }
}

void part1() {
  long acc = 2026;
  for (auto const &instr : program)
    acc = instr.execute(acc);
  cout << acc << '\n';
}

void part2() {
  nums ns{{2026, 2026}};
  for (size_t i = program.size(); i-- > 0;)
    ns = program[i].reverse(ns);
  cout << count(ns) << '\n';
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
