#pragma once
#include <vector>

namespace voltmesh {
bool solve_dense(std::vector<double>& A, std::vector<double>& b, int n, double* residual = nullptr);
}  // namespace voltmesh
