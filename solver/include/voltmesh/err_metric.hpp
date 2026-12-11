#pragma once
#include "voltmesh/types.hpp"
#include <vector>

namespace voltmesh {
SolveReport compare_vectors(const std::vector<double>& got, const std::vector<double>& ref,
                            double err_cap, const std::string& label);
}  // namespace voltmesh
