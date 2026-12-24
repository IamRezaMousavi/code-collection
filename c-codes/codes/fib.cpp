/*
 * https://quera.org/problemset/17675
 */

#include <iostream>
#include <vector>

std::vector<bool> fibonacci(int n) {
  std::vector<bool> is_fibonacci(n + 1, false);

  int a = 0, b = 1;
  while (a <= n) {
    is_fibonacci[a] = true;

    int next = a + b;
    a = b;
    b = next;
  }

  return is_fibonacci;
}

int main() {
  int n;
  std::cin >> n;

  std::vector<bool> is_fibonacci = fibonacci(n);

  for (int i = 1; i <= n; ++i)
    std::cout << (is_fibonacci[i] ? '+' : '-');
  std::cout << '\n';

  return 0;
}
