#include "voltmesh/stamp.hpp"
#include <algorithm>
#include <cmath>

namespace voltmesh {
namespace {

inline void add(std::vector<double>& A, int n, int r, int c, double v) {
  if (r <= 0 || c <= 0 || r > n || c > n) return;
  A[(r - 1) * n + (c - 1)] += v;
}
inline void add_b(std::vector<double>& b, int n, int r, double v) {
  if (r <= 0 || r > n) return;
  b[r - 1] += v;
}

double diode_g(double vd, double Is) {
  const double Vt = 0.026;
  // dI/dV = Is/Vt * exp(vd/Vt)
  double eg = std::exp(std::min(vd / Vt, 40.0));
  return (Is / Vt) * eg;
}
double diode_i(double vd, double Is) {
  const double Vt = 0.026;
  return Is * (std::exp(std::min(vd / Vt, 40.0)) - 1.0);
}

}  // namespace

MnaSystem build_dc_system(const Netlist& nl, const CaseMeta& meta,
                          const std::vector<double>& node_guess) {
  MnaSystem sys;
  sys.n_nodes = nl.max_node;
  for (size_t i = 0; i < nl.devices.size(); ++i) {
    if (nl.devices[i].kind == DevKind::V) sys.vsrc_index.push_back(static_cast<int>(i));
  }
  sys.n_vsrc = static_cast<int>(sys.vsrc_index.size());
  sys.n = sys.n_nodes + sys.n_vsrc;
  sys.A.assign(sys.n * sys.n, 0.0);
  sys.b.assign(sys.n, 0.0);
  const int N = sys.n;

  auto node_v = [&](int node) -> double {
    if (node <= 0) return 0.0;
    if (node < static_cast<int>(node_guess.size())) return node_guess[node];
    return 0.0;
  };

  for (const auto& d : nl.devices) {
    if (d.kind == DevKind::R) {
      double g = 1.0 / d.value;
      add(sys.A, N, d.n1, d.n1, g);
      add(sys.A, N, d.n2, d.n2, g);
      add(sys.A, N, d.n1, d.n2, -g);
      add(sys.A, N, d.n2, d.n1, -g);
    } else if (d.kind == DevKind::I) {
      add_b(sys.b, N, d.n1, -d.value);
      add_b(sys.b, N, d.n2, d.value);
    } else if (d.kind == DevKind::G) {
      // I from n1->n2 = gm * (Vnc1 - Vnc2)
      double gm = d.value;
      add(sys.A, N, d.n1, d.nc1, gm);
      add(sys.A, N, d.n1, d.nc2, -gm);
      add(sys.A, N, d.n2, d.nc1, -gm);
      add(sys.A, N, d.n2, d.nc2, gm);
    } else if (d.kind == DevKind::D) {
      double vd = node_v(d.n1) - node_v(d.n2);
      if (meta.damp == DampMode::Limit) {
        if (vd > 0.8) vd = 0.8;
        if (vd < -0.8) vd = -0.8;
      }
      double geq = diode_g(vd, d.value);
      double ieq = diode_i(vd, d.value) - geq * vd;
      add(sys.A, N, d.n1, d.n1, geq);
      add(sys.A, N, d.n2, d.n2, geq);
      add(sys.A, N, d.n1, d.n2, -geq);
      add(sys.A, N, d.n2, d.n1, -geq);
      add_b(sys.b, N, d.n1, -ieq);
      add_b(sys.b, N, d.n2, ieq);
    } else if (d.kind == DevKind::C || d.kind == DevKind::L) {
      // open / short handled in transient; for DC: C open, L short
      if (d.kind == DevKind::L) {
        double g = 1e6;  // near short
        add(sys.A, N, d.n1, d.n1, g);
        add(sys.A, N, d.n2, d.n2, g);
        add(sys.A, N, d.n1, d.n2, -g);
        add(sys.A, N, d.n2, d.n1, -g);
      }
    }
  }

  if (meta.gmin == GminMode::Inject) {
    for (int n = 1; n <= sys.n_nodes; ++n) {
      add(sys.A, N, n, n, meta.gmin_value);
    }
  }

  for (int vi = 0; vi < sys.n_vsrc; ++vi) {
    const auto& d = nl.devices[sys.vsrc_index[vi]];
    int row = sys.n_nodes + vi + 1;  // 1-based for add()
    // +V at n1, - at n2: V(n1)-V(n2)=value ; current unknown leaves n1 into source
    add(sys.A, N, d.n1, row, 1.0);
    add(sys.A, N, d.n2, row, -1.0);
    add(sys.A, N, row, d.n1, 1.0);
    add(sys.A, N, row, d.n2, -1.0);
    add_b(sys.b, N, row, d.value);
  }
  return sys;
}

void stamp_transient_companions(MnaSystem& sys, const Netlist& nl, const CaseMeta& meta,
                                const std::vector<double>& prev_v,
                                const std::vector<double>& /*prev_i_c*/,
                                const std::vector<double>& prev_i_l, double h, bool /*first_step*/) {
  const int N = sys.n;
  auto pv = [&](int node) -> double {
    if (node <= 0) return 0.0;
    if (node < static_cast<int>(prev_v.size())) return prev_v[node];
    return 0.0;
  };

  int l_idx = 0;
  for (const auto& d : nl.devices) {
    if (d.kind == DevKind::C) {
      double geq = 0.0;
      double ieq = 0.0;
      if (meta.integrate == IntegrateMode::Be) {
        geq = d.value / h;
        ieq = geq * (pv(d.n1) - pv(d.n2));
      } else {
        // trapezoidal companion
        geq = 2.0 * d.value / h;
        ieq = geq * (pv(d.n1) - pv(d.n2));  // + previous current approx folded
      }
      add(sys.A, N, d.n1, d.n1, geq);
      add(sys.A, N, d.n2, d.n2, geq);
      add(sys.A, N, d.n1, d.n2, -geq);
      add(sys.A, N, d.n2, d.n1, -geq);
      add_b(sys.b, N, d.n1, ieq);
      add_b(sys.b, N, d.n2, -ieq);
    } else if (d.kind == DevKind::L) {
      double geq = 0.0;
      double ieq = 0.0;
      double i_prev = (l_idx < static_cast<int>(prev_i_l.size())) ? prev_i_l[l_idx] : 0.0;
      if (meta.integrate == IntegrateMode::Be) {
        geq = h / d.value;
        ieq = i_prev;
      } else {
        geq = h / (2.0 * d.value);
        ieq = i_prev + geq * (pv(d.n1) - pv(d.n2));
      }
      add(sys.A, N, d.n1, d.n1, geq);
      add(sys.A, N, d.n2, d.n2, geq);
      add(sys.A, N, d.n1, d.n2, -geq);
      add(sys.A, N, d.n2, d.n1, -geq);
      add_b(sys.b, N, d.n1, -ieq);
      add_b(sys.b, N, d.n2, ieq);
      ++l_idx;
    }
  }
}

}  // namespace voltmesh
