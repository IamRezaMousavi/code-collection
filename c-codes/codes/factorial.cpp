/*
 * https://quera.org/problemset/356503
 */

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace std;

constexpr uint64_t MOD = 1e9 + 7;

// Sieve of Eratosthenes:
// Returns a boolean array where is_prime[i] is true
// if and only if i is a prime number (2 <= i <= n).
vector<bool> primes(int n) {
  vector<bool> is_prime(n + 1, true);

  is_prime[0] = false;

  if (n >= 1)
    is_prime[1] = false;

  for (int i = 2; i * i <= n; ++i) {
    if (is_prime[i]) {
      // Mark all multiples of i as composite.
      // Start from i*i because smaller multiples
      // have already been marked by smaller primes.
      for (int j = i * i; j <= n; j += i)
        is_prime[j] = false;
    }
  }

  return is_prime;
}

/*
 * Legendre's formula:
 *
 *                  b       |              |
 *                 ---      |              |
 *  e_p(n!) =      \        | floor(b/p^k) |
 *                 /        |              |
 *                 ---      \             /
 *                k >= 1
 *
 * so
 *
 *                  b       |              |     |              |
 *                 ---      |              |     |              |
 *  e_p(b! / a!) = \        | floor(b/p^k) |  -  | floor(a/p^k) |
 *                 /        |              |     |              |
 *                 ---      \             /      \              /
 *                k >= 1
 *
 * Returns the exponent of prime p in the prime factorization
 * of b! / a!.
 */
uint64_t prime_exponent(int p, int a, int b) {
  uint64_t exponent = 0;

  for (uint64_t k = p; k <= b; k *= p)
    exponent += b / k - a / k;

  return exponent;
}

/*
 * Divisor-counting formula:
 *
 *  If N = p1^e1 * p2^e2 * ... * pn^en, then:
 *
 *  D(N) = (e1 + 1) * (e2 + 1) * ... * (en + 1)
 *
 *  Calculates the number of positive divisors
 *  modulo MOD.
 */
uint64_t count_divisors(int a, int b) {
  vector<bool> is_prime = primes(b);

  uint64_t ans = 1;

  for (int p = 2; p <= b; ++p) {
    if (!is_prime[p])
      continue;

    uint64_t exponent = prime_exponent(p, a, b);

    ans = ans * (exponent + 1) % MOD;
  }

  return ans;
}

uint64_t factorial(uint64_t n) {
  uint64_t result = 1;
  for (uint64_t i = 2; i <= n; ++i) {
    result *= i;
  }
  return result;
}

std::vector<uint64_t> divisors(uint64_t n) {
  std::vector<uint64_t> res;

  for (uint64_t i = 1; i <= n / i; ++i) { // end: sqrt(n) == (i * i <= n) == (i <= n /i)
    if (n % i == 0) {
      res.push_back(i);
      if (i != n / i) {
        res.push_back(n / i);
      }
    }
  }
  std::sort(res.begin(), res.end());
  return res;
}

int main() {
  int a, b;
  cin >> a >> b;

  cout << count_divisors(a, b) << '\n';

  return 0;
}
