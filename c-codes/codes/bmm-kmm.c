/**
 * @Author: S.Reza Mousavi
 * @Date:   2021-12-23 18:32:28
 * @Last Modified by:   Reza Mousavi
 * @Last Modified time: 2026-12-10 16:51:09
 */
#include <stdio.h>

int gcd(int a, int b) {
  while (b != 0) {
    int temp = b;
    b = a % b;
    a = temp;
  }
  return a;
}

int lcm(int a, int b) {
  /*
                a * b
  LCM(a, b) = -----------
               gcd(a, b)
  */
  return a / gcd(a, b) * b;
}

int main(int argc, const char *argv[]) {
  int x, y;
  printf("Please Enter two number:");
  scanf("%d %d", &x, &y);

  printf("GCD: %d\n", gcd(y, x));
  printf("LCM: %d\n", lcm(y, x));

  return 0;
}
