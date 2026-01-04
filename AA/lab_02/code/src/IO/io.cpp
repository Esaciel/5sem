#include "io.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

bool is_natural_number(string s) {
  bool f = false;
  for (char ch : s) {
    if (!isdigit(ch))
      return false;
    if (ch != '0')
      f = true;
  }
  return f;
}

bool read_mode() {
  string line;
  cin >> line;
  if (line == "REC")
    return REC;
  if (line == "NONREC")
    return NONREC;
  throw invalid_argument("Неверный режим работы");
}

int read_number() {
  string line;
  cin >> line;
  if (!is_natural_number(line))
    throw invalid_argument("n должно быть натуральным числом");
  return stoi(line);
}

size_t read_bound() {
  string line;
  cin >> line;
#ifdef APP_CLI
  if (line.size() < 3 || line[0] != 'k' || line[1] != '=') {
    throw invalid_argument("Формат ввода: k=<натуральное число>");
  }
  string number_str = line.substr(2);
  if (!is_natural_number(number_str))
    throw invalid_argument("k должно быть натуральным числом");
  return stoi(number_str);
#else
  if (!is_natural_number(line))
    throw invalid_argument("k должно быть натуральным числом");
  return stoi(line);
#endif // APP_CLI
}
