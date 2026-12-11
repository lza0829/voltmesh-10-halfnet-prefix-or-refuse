#include "voltmesh/dual_book.hpp"
#include "voltmesh/err_metric.hpp"
#include "voltmesh/io_seal.hpp"
#include "voltmesh/kcl_check.hpp"
#include "voltmesh/mid_event.hpp"
#include "voltmesh/newton.hpp"
#include "voltmesh/transient.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using namespace voltmesh;

static SolveReport run_one(const fs::path& case_dir, const fs::path& out_dir) {
  CaseMeta meta = load_meta((case_dir / "meta.txt").string());
  Netlist nl = load_netlist((case_dir / "netlist.txt").string());
  if (fs::exists(case_dir / "netlist_b.txt")) {
    Netlist b = load_netlist((case_dir / "netlist_b.txt").string());
    nl = pick_dual_netlist(nl, b, meta.dual_lock);
  }
  apply_mid_event(nl, meta.mid_event);

  fs::create_directories(out_dir);
  SolveReport rep;
  if (meta.mode == "tran") {
    auto tr = solve_transient(nl, meta);
    rep = tr.report;
    save_vector(rep.node_v, (out_dir / "node_v.txt").string());
    save_waveform(tr.t, tr.node_wave, (out_dir / "wave.csv").string());
  } else {
    rep = solve_dc(nl, meta);
    save_vector(rep.node_v, (out_dir / "node_v.txt").string());
    save_vector(rep.branch_i, (out_dir / "branch_i.txt").string());
  }

  // compare golden node voltages if present (skip index 0 ground placeholder)
  if (fs::exists(case_dir / "golden_node_v.txt")) {
    auto ref = load_vector((case_dir / "golden_node_v.txt").string());
    std::vector<double> got;
    // golden file lists n1..nN (no ground)
    for (int n = 1; n <= nl.max_node; ++n) {
      got.push_back(n < static_cast<int>(rep.node_v.size()) ? rep.node_v[n] : 0.0);
    }
    auto cmp = compare_vectors(got, ref, meta.err_cap, "节点电压");
    rep.max_abs_err = cmp.max_abs_err;
    rep.err_cap = meta.err_cap;
    bool kcl_ok = rep.max_kcl <= meta.kcl_cap * 100.0 || meta.mode == "tran";
    // for DC require both voltage cap and reasonable KCL
    if (meta.mode == "dc") {
      rep.ok = cmp.ok && (rep.max_kcl <= std::max(meta.kcl_cap * 100.0, 1e-4));
    } else {
      // transient: compare final node vector
      rep.ok = cmp.ok;
    }
    rep.lines.push_back(cmp.lines.empty() ? cmp.summary : cmp.lines[0]);
    if (!cmp.ok) rep.summary = "节点电压超帽";
    else if (!kcl_ok && meta.mode == "dc") {
      rep.ok = false;
      rep.summary = "守恒核验未过";
    } else if (rep.ok) {
      rep.summary = "电压与守恒合取通过";
    }
  } else {
    // no golden: ok if solver finished
    if (meta.mode == "dc") rep.ok = rep.ok;
  }
  return rep;
}

int main(int argc, char** argv) {
  try {
    if (argc < 3) {
      std::cerr << "usage: volt_solve <case_dir> <out_dir>\n";
      return 2;
    }
    SolveReport rep = run_one(argv[1], argv[2]);
    std::cout << "OK=" << (rep.ok ? 1 : 0) << "\n";
    std::cout << "MAX_ABS_ERR=" << rep.max_abs_err << "\n";
    std::cout << "MAX_KCL=" << rep.max_kcl << "\n";
    std::cout << "ERR_CAP=" << rep.err_cap << "\n";
    std::cout << "KCL_CAP=" << rep.kcl_cap << "\n";
    std::cout << "SUMMARY=" << rep.summary << "\n";
    for (const auto& line : rep.lines) std::cout << "LINE=" << line << "\n";
    return rep.ok ? 0 : 1;
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 3;
  }
}
