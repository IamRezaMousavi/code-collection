/*
 * https://quera.org/problemset/294
 */

#include <cmath>
#include <cstdio>
#include <utility>

int main() {
  double a, b, c;
  scanf("%lf%lf%lf", &a, &b, &c);

  const double EPS = 1e-9;

  if (std::fabs(a) < EPS) {   // a == 0
    if (std::fabs(b) < EPS) { // b == 0
      printf("IMPOSSIBLE\n");
    } else {
      // bx + c = 0
      double ans = -c / b;
      if (std::fabs(ans) < EPS)
        ans = 0.0;
      printf("%.3lf\n", ans);
    }
    return 0;
  }

  const double delta = b * b - 4.0 * a * c;
  if (delta < -EPS) { // delta < 0
    printf("IMPOSSIBLE\n");
    return 0;
  }

  const double denominator = 2.0 * a;
  if (std::fabs(delta) < EPS) { // delta == 0
    double ans = (-b) / denominator;
    if (std::fabs(ans) < EPS)
      ans = 0.0;
    printf("%.3lf\n", ans);
    return 0;
  }

  const double sqrt_delta = std::sqrt(delta);
  double ans1 = (-b - sqrt_delta) / denominator;
  double ans2 = (-b + sqrt_delta) / denominator;

  if (ans1 > ans2)
    std::swap(ans1, ans2);

  if (std::fabs(ans1) < EPS)
    ans1 = 0.0;
  if (std::fabs(ans2) < EPS)
    ans2 = 0.0;

  printf("%.3lf\n%.3lf\n", ans1, ans2);
  return 0;
}
