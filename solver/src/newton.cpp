#include "voltmesh/newton.hpp"
#include "voltmesh/dense_lu.hpp"
#include "voltmesh/kcl_check.hpp"
#include "voltmesh/stamp.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace voltmesh {

SolveReport solve_dc(const Netlist& nl, const CaseMeta& meta) {
  SolveReport rep;
  rep.err_cap = meta.err_cap;
  rep.kcl_cap = meta.kcl_cap;

  std::vector<double> guess(nl.max_node + 1, 0.0);
  int iters = 0;
  bool converged = false;
  std::vector<double> vsrc_i;

  // source stepping scale if damp=source
  const int stages = (meta.damp == DampMode::Source) ? 5 : 1;

  for (int stage = 1; stage <= stages; ++stage) {
    double scale = static_cast<double>(stage) / stages;
    Netlist staged = nl;
    for (auto& d : staged.devices) {
      if (d.kind == DevKind::V || d.kind == DevKind::I) d.value *= scale;
    }

    for (iters = 0; iters < meta.max_newton; ++iters) {
      MnaSystem sys = build_dc_system(staged, meta, guess);
      if (sys.n == 0) {
        rep.summary = "空网表";
        rep.ok = false;
        return rep;
      }
      std::vector<double> A = sys.A;
      std::vector<double> x = sys.b;
      if (!solve_dense(A, x, sys.n)) {
        if (meta.gmin == GminMode::Reject) {
          rep.summary = "矩阵奇异，已按拒解标红";
          rep.ok = false;
          rep.lines.push_back("奇异=1");
          return rep;
        }
        // retry with stronger gmin
        CaseMeta m2 = meta;
        m2.gmin_value = std::max(meta.gmin_value, 1e-9);
        sys = build_dc_system(staged, m2, guess);
        A = sys.A;
        x = sys.b;
        if (!solve_dense(A, x, sys.n)) {
          rep.summary = "矩阵奇异且注入后仍失败";
          rep.ok = false;
          return rep;
        }
      }

      double dvmax = 0.0;
      for (int n = 1; n <= sys.n_nodes; ++n) {
        double nv = x[n - 1];
        dvmax = std::max(dvmax, std::fabs(nv - guess[n]));
        guess[n] = nv;
      }
      vsrc_i.assign(sys.n_vsrc, 0.0);
      for (int vi = 0; vi < sys.n_vsrc; ++vi) vsrc_i[vi] = x[sys.n_nodes + vi];

      auto bi = compute_branch_currents(staged, guess, vsrc_i);
      double kcl = max_kcl_residual(staged, guess, bi);
      bool ok_step = false;
      if (meta.converge == ConvergeMode::Volt) ok_step = (dvmax < 1e-8);
      else ok_step = (kcl < meta.kcl_cap * 10.0);
      if (ok_step) { converged = true; break; }
    }
  }

  rep.newton_iters = iters + 1;
  rep.node_v = guess;
  rep.branch_i = compute_branch_currents(nl, guess, vsrc_i);
  // recompute with unscaled netlist voltages: last guess already at full scale after stages
  rep.max_kcl = max_kcl_residual(nl, guess, rep.branch_i);
  rep.ok = converged && (rep.max_kcl <= meta.kcl_cap * 100.0);
  std::ostringstream oss;
  oss << (rep.ok ? "静点推算完成" : "静点未收敛");
  rep.summary = oss.str();
  rep.lines.push_back("牛顿步=" + std::to_string(rep.newton_iters));
  rep.lines.push_back("守恒残差=" + std::to_string(rep.max_kcl));
  for (int n = 1; n <= nl.max_node; ++n) {
    rep.lines.push_back("节点" + std::to_string(n) + "=" + std::to_string(guess[n]));
  }
  return rep;
}

}  // namespace voltmesh
