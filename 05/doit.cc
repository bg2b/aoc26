// -*- C++ -*-
// g++ -std=c++20 -Wall -g -o doit doit.cc
// ./doit 1 < input  # part 1
// ./doit 2 < input  # part 2

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <format>
#include <algorithm>
#include <cctype>
#include <cassert>

using namespace std;

using press = function<int(int)>;

vector<press> read() {
  vector<press> result;
  for (string button; cin >> button; ) {
    assert(button.front() == '[' && button.back() == ']');
    button = button.substr(1, button.length() - 2);
    assert(!button.empty());
    if (button.length() == 1) {
      assert(isdigit(button[0]));
      int val = button[0] - '0';
      result.push_back([=](int x) { return 10 * x + val; });
    } else if (button[0] == '*' || button[0] == '/') {
      assert(button.length() >= 2);
      int sc = stoi(button.substr(1));
      if (button[0] == '*')
        result.push_back([=](int x) { return sc * x; });
      else
        result.push_back([=](int x) { return x / sc; });
    } else if (button == "bksp")
      result.push_back([](int x) { return x / 10; });
    else if (button == "oct") {
      result.push_back([](int x) { return stoi(format("{:o}", x)); });
    } else {
      assert(button.length() == 4 && button.substr(1, 2) == "->");
      char from = button.front();
      char to = button.back();
      assert(isdigit(from) && isdigit(to));
      result.push_back([=](int x) {
        auto s = format("{}", x);
        replace(s.begin(), s.end(), from, to);
        return stoi(s);
      });
    }
  }
  return result;
}

void solve(int num_presses) {
  auto buttons = read();
  int const max = 9999;
  vector<bool> seen(max + 1, false);
  // new_values is the search frontier
  vector<int> new_values{0};
  seen[0] = true;
  int total_seen = 0;
  for (int _ = 0; _ < num_presses && !new_values.empty(); ++_) {
    vector<int> values;
    swap(values, new_values);
    // For every frontier value, press each button 
    for (int x : values)
      for (auto const &button : buttons)
        if (int y = button(x); y <= max && !seen[y]) {
          // New cook time found
          new_values.push_back(y);
          seen[y] = true;
          total_seen += y;
        }
  }
  cout << total_seen << '\n';
}

void part1() { solve(3); }
void part2() { solve(9999); }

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
