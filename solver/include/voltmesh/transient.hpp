#pragma once
#include "voltmesh/types.hpp"
#include <vector>

namespace voltmesh {
struct TranResult {
  SolveReport report;
  std::vector<double> t;
  std::vector<std::vector<double>> node_wave;  // time x node
};
TranResult solve_transient(const Netlist& nl, const CaseMeta& meta);
}  // namespace voltmesh
