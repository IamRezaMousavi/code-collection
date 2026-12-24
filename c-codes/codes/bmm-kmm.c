/**
 * @Author: S.Reza Mousavi
 * @Date:   2021-12-23 18:32:28
 * @Last Modified by:   Reza Mousavi
 * @Last Modified time: 2026-12-25 00:43:41
 */

/*
 * https://quera.org/problemset/590
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

uint64_t gcd(uint64_t a, uint64_t b) {
  while (b != 0) {
    uint64_t temp = b;
    b = a % b;
    a = temp;
  }
  return a;
}

uint64_t lcm(uint64_t a, uint64_t b) {
  /*
                a * b
  LCM(a, b) = -----------
               gcd(a, b)
  */
  return a / gcd(a, b) * b;
}

int main(int argc, const char *argv[]) {
  uint64_t x, y;
  scanf("%" SCNu64 " %" SCNu64, &x, &y);
  printf("%" PRIu64 " %" PRIu64 "\n", gcd(x, y), lcm(x, y));
  return 0;
}
