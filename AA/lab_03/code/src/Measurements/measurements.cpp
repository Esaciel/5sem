#include "measurements.hpp"
#include "solution.hpp"
#include <ctime>
#include <iostream>

clock_t iter_wrap(int n) {
  clock_t time;
  time = clock();
  iterative(n);
  time = clock() - time;
  return time;
}

clock_t rec_wrap(int n) {
  clock_t time;
  time = clock();
  recursive(n);
  time = clock() - time;
  return time;
}

void measure(bool mode, int n, size_t k) {
  if (k <= 0)
    throw std::invalid_argument("Число итераций k должно быть положительным");
  using func_ptr = clock_t (*)(int);
  func_ptr func;
  switch (mode) {
  case REC:
    func = rec_wrap;
    break;
  case NONREC:
    func = iter_wrap;
    break;
    // default:         REC и NONREC это bool, дефолта быть не может
  }
  clock_t summary_time{};
  for (size_t i = 0; i < k; ++i) {
    summary_time += func(n);
  }
  double result = static_cast<double>(summary_time) / (k * CLOCKS_PER_SEC);
#ifndef APP_UNIT
  std::cout << result << std::endl;
#else
  (void)result;
#endif // APP_UNIT
}
