#pragma once
#include "voltmesh/types.hpp"
#include <vector>

namespace voltmesh {

struct MnaSystem {
  int n_nodes{0};
  int n_vsrc{0};
  int n{0};  // total unknowns = n_nodes + n_vsrc
  std::vector<double> A;  // row-major n*n
  std::vector<double> b;
  std::vector<int> vsrc_index;  // device index of voltage sources in order
};

MnaSystem build_dc_system(const Netlist& nl, const CaseMeta& meta,
                          const std::vector<double>& node_guess);
void stamp_transient_companions(MnaSystem& sys, const Netlist& nl, const CaseMeta& meta,
                                const std::vector<double>& prev_v,
                                const std::vector<double>& prev_i_c,
                                const std::vector<double>& prev_i_l, double h, bool first_step);

}  // namespace voltmesh
