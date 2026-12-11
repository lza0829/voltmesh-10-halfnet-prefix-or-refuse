#pragma once
#include "voltmesh/types.hpp"
#include <vector>

namespace voltmesh {
double max_kcl_residual(const Netlist& nl, const std::vector<double>& node_v,
                        const std::vector<double>& branch_i);
std::vector<double> compute_branch_currents(const Netlist& nl, const std::vector<double>& node_v,
                                            const std::vector<double>& vsrc_i);
}  // namespace voltmesh
