#include "voltmesh/dense_lu.hpp"
#include <cmath>
#include <algorithm>

namespace voltmesh {

bool solve_dense(std::vector<double>& A, std::vector<double>& b, int n, double* residual) {
  if (n <= 0) return false;
  std::vector<int> piv(n);
  for (int i = 0; i < n; ++i) piv[i] = i;

  for (int k = 0; k < n; ++k) {
    int pivrow = k;
    double best = std::fabs(A[piv[k] * n + k]);
    for (int i = k + 1; i < n; ++i) {
      double v = std::fabs(A[piv[i] * n + k]);
      if (v > best) { best = v; pivrow = i; }
    }
    if (best < 1e-18) return false;
    std::swap(piv[k], piv[pivrow]);
    for (int i = k + 1; i < n; ++i) {
      double f = A[piv[i] * n + k] / A[piv[k] * n + k];
      A[piv[i] * n + k] = f;
      for (int j = k + 1; j < n; ++j) {
        A[piv[i] * n + j] -= f * A[piv[k] * n + j];
      }
    }
  }

  std::vector<double> y(n), x(n);
  for (int i = 0; i < n; ++i) {
    double s = b[piv[i]];
    for (int j = 0; j < i; ++j) s -= A[piv[i] * n + j] * y[j];
    y[i] = s;
  }
  for (int i = n - 1; i >= 0; --i) {
    double s = y[i];
    for (int j = i + 1; j < n; ++j) s -= A[piv[i] * n + j] * x[j];
    x[i] = s / A[piv[i] * n + i];
  }
  b = x;
  if (residual) *residual = 0.0;
  return true;
}

}  // namespace voltmesh
