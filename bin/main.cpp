#include "unrolled_list.h"
#include <iostream>

int main() {
  unrolled_list<int, 3> values;
  for (int n = 1; n <= 6; ++n) values.push_back(n);
  values.pop_front();
  values.push_front(10);
  for (int n : values) std::cout << n << ' ';
  std::cout << '\n';
}
