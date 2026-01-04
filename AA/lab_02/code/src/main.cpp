#include "io.hpp"
#include "measurements.hpp"
#include <iostream>

using namespace std;

#ifdef APP_CLI
int main() {
  bool mode;
  int n;
  size_t k;
  try {
    mode = read_mode();
    n = read_number();
    k = read_bound();
    measure(mode, n, k);
  } catch (exception &e) {
    cout << e.what() << endl;
    return 1;
  }
  return 0;
}
#endif // APP_CLI

#ifdef APP_TUI
int main() {
  bool mode;
  int n;
  size_t k;
  string buffer;
  cout << "   Лабораторная работа #2 по дисциплине 'Анализ алгоритмов'\n  "
          "Автор - Байгарин Алан, ИУ7-52Б\n  Задание: "
          "вывести числа от 1 до n\n"
       << endl;
  while (true) {
    while (true) {
      cout << "Введите режим работы -- REC (рекурсивный) / NONREC "
              "(итеративный): "
           << flush;
      try {
        mode = read_mode();
        break;
      } catch (exception &e) {
        cout << e.what() << endl;
      }
    }
    while (true) {
      cout << "Введите натуральное число n, до которого производить вывод: "
           << flush;
      try {
        n = read_number();
        break;
      } catch (exception &e) {
        cout << e.what() << endl;
      }
    }
    while (true) {
      cout << "Введите натуральное число k -- количество итераций для замера "
              "времени: "
           << flush;
      try {
        k = read_bound();
        break;
      } catch (exception &e) {
        cout << e.what() << endl;
      }
    }
    try {
      measure(mode, n, k);
    } catch (exception &e) {
      cout << e.what() << endl;
      return 1;
    }
    cout << "Введите end для завершения программы, или что угодно для "
            "очередного замера: "
         << flush;
    cin >> buffer;
    if (buffer == "end") {
      break;
    }
  }
  return 0;
}
#endif // APP_TUI