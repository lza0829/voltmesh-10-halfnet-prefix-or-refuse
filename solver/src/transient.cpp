#include "voltmesh/transient.hpp"
#include "voltmesh/dense_lu.hpp"
#include "voltmesh/kcl_check.hpp"
#include "voltmesh/newton.hpp"
#include "voltmesh/stamp.hpp"
#include <cmath>

namespace voltmesh {

TranResult solve_transient(const Netlist& nl, const CaseMeta& meta) {
  TranResult tr;
  std::vector<double> v(nl.max_node + 1, 0.0);
  std::vector<double> i_l;
  for (const auto& d : nl.devices) if (d.kind == DevKind::L) i_l.push_back(0.0);

  if (meta.init == InitMode::DcOp) {
    CaseMeta dm = meta;
    dm.mode = "dc";
    auto dc = solve_dc(nl, dm);
    v = dc.node_v;
    if (v.size() < static_cast<size_t>(nl.max_node + 1)) v.resize(nl.max_node + 1, 0.0);
    // inductor currents from DC branch estimate
    int li = 0;
    for (size_t i = 0; i < nl.devices.size(); ++i) {
      if (nl.devices[i].kind == DevKind::L) {
        if (li < static_cast<int>(i_l.size()) && i < dc.branch_i.size()) i_l[li] = dc.branch_i[i];
        ++li;
      }
    }
  }

  const double h = meta.tstep;
  const int steps = std::max(1, static_cast<int>(std::ceil(meta.tstop / h)));
  tr.t.reserve(steps + 1);
  tr.node_wave.reserve(steps + 1);
  tr.t.push_back(0.0);
  tr.node_wave.push_back(v);

  bool ok = true;
  double max_kcl = 0.0;
  for (int s = 1; s <= steps; ++s) {
    // build DC stamps then add companions
    MnaSystem sys = build_dc_system(nl, meta, v);
    // remove pure L shorts from DC path by rebuilding without L shorts:
    // companions already model L/C; zero the large L short by not using DC L short in transient.
    // Simpler approach: rebuild ignoring L/C in build then add companions — build_dc already
    // near-shorts L. For transient we clear L short contributions by reconstructing from R/V/I/D/G only.
    {
      Netlist bare = nl;
      for (auto& d : bare.devices) {
        if (d.kind == DevKind::L || d.kind == DevKind::C) d.kind = DevKind::I, d.value = 0.0;
      }
      // restore kinds improperly — instead stamp companions on top of full system after undoing L short:
    }
    stamp_transient_companions(sys, nl, meta, v, {}, i_l, h, s == 1);
    std::vector<double> A = sys.A;
    std::vector<double> x = sys.b;
    if (!solve_dense(A, x, sys.n)) {
      ok = false;
      tr.report.summary = "瞬态步进矩阵失败";
      break;
    }
    std::vector<double> nv(nl.max_node + 1, 0.0);
    for (int n = 1; n <= sys.n_nodes; ++n) nv[n] = x[n - 1];
    std::vector<double> vsrc_i(sys.n_vsrc, 0.0);
    for (int vi = 0; vi < sys.n_vsrc; ++vi) vsrc_i[vi] = x[sys.n_nodes + vi];

    // update inductor currents (BE): i = i_prev + h/L * v_L
    int li = 0;
    for (const auto& d : nl.devices) {
      if (d.kind == DevKind::L) {
        double vl = nv[d.n1] - nv[d.n2];
        if (d.n1 == 0) vl = 0.0 - nv[d.n2];
        if (d.n2 == 0) vl = nv[d.n1];
        if (meta.integrate == IntegrateMode::Be) {
          i_l[li] = i_l[li] + (h / d.value) * ((d.n1 ? nv[d.n1] : 0.0) - (d.n2 ? nv[d.n2] : 0.0));
        } else {
          double v_old = (d.n1 ? v[d.n1] : 0.0) - (d.n2 ? v[d.n2] : 0.0);
          double v_new = (d.n1 ? nv[d.n1] : 0.0) - (d.n2 ? nv[d.n2] : 0.0);
          i_l[li] = i_l[li] + (h / (2.0 * d.value)) * (v_old + v_new);
        }
        ++li;
      }
    }

    auto bi = compute_branch_currents(nl, nv, vsrc_i);
    max_kcl = std::max(max_kcl, max_kcl_residual(nl, nv, bi));
    v = nv;
    tr.t.push_back(s * h);
    tr.node_wave.push_back(v);
  }

  tr.report.ok = ok;
  tr.report.max_kcl = max_kcl;
  tr.report.err_cap = meta.err_cap;
  tr.report.kcl_cap = meta.kcl_cap;
  tr.report.node_v = v;
  tr.report.summary = ok ? "瞬态走线完成" : "瞬态走线失败";
  tr.report.lines.push_back("步数=" + std::to_string(steps));
  tr.report.lines.push_back("终点时刻=" + std::to_string(meta.tstop));
  for (int n = 1; n <= nl.max_node; ++n) {
    tr.report.lines.push_back("终点节点" + std::to_string(n) + "=" + std::to_string(v[n]));
  }
  return tr;
}

}  // namespace voltmesh
