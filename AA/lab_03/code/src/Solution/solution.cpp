#include "solution.hpp"
#include <iostream>

using namespace std;

void iterative(int n) {
  for (int i = 1; i <= n; ++i)
#ifndef APP_UNIT
  {
    cout << i << ' ';
  }
  cout << endl;
#else
  {
  }
#endif // APP_TUI
}

void recursive(int n, int current) {
  if (current > n)
#ifndef APP_UNIT
  {
    cout << endl;
    return;
  }
  cout << current << ' ';
#else
  {
    return;
  }
#endif // APP_TUI
  recursive(n, current + 1);
}