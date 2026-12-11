#include "voltmesh/kcl_check.hpp"
#include <algorithm>
#include <cmath>

namespace voltmesh {

std::vector<double> compute_branch_currents(const Netlist& nl, const std::vector<double>& node_v,
                                            const std::vector<double>& vsrc_i) {
  auto v = [&](int n) -> double {
    if (n <= 0) return 0.0;
    if (n < static_cast<int>(node_v.size())) return node_v[n];
    return 0.0;
  };
  std::vector<double> bi;
  int vi = 0;
  for (const auto& d : nl.devices) {
    if (d.kind == DevKind::R) {
      bi.push_back((v(d.n1) - v(d.n2)) / d.value);
    } else if (d.kind == DevKind::I) {
      bi.push_back(d.value);
    } else if (d.kind == DevKind::V) {
      double cur = (vi < static_cast<int>(vsrc_i.size())) ? vsrc_i[vi] : 0.0;
      bi.push_back(cur);
      ++vi;
    } else if (d.kind == DevKind::D) {
      const double Vt = 0.026;
      double vd = v(d.n1) - v(d.n2);
      bi.push_back(d.value * (std::exp(std::min(vd / Vt, 40.0)) - 1.0));
    } else if (d.kind == DevKind::G) {
      bi.push_back(d.value * (v(d.nc1) - v(d.nc2)));
    } else if (d.kind == DevKind::C) {
      bi.push_back(0.0);  // DC
    } else if (d.kind == DevKind::L) {
      bi.push_back((v(d.n1) - v(d.n2)) * 1e6);
    } else {
      bi.push_back(0.0);
    }
  }
  return bi;
}

double max_kcl_residual(const Netlist& nl, const std::vector<double>& node_v,
                        const std::vector<double>& branch_i) {
  std::vector<double> sum(nl.max_node + 1, 0.0);
  for (size_t i = 0; i < nl.devices.size(); ++i) {
    const auto& d = nl.devices[i];
    double cur = (i < branch_i.size()) ? branch_i[i] : 0.0;
    // current leaving n1 into device toward n2
    if (d.n1 > 0) sum[d.n1] -= cur;
    if (d.n2 > 0) sum[d.n2] += cur;
  }
  double mx = 0.0;
  for (int n = 1; n <= nl.max_node; ++n) mx = std::max(mx, std::fabs(sum[n]));
  return mx;
}

}  // namespace voltmesh
