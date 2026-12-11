#pragma once
#include <string>
#include <vector>

namespace voltmesh {

enum class DevKind { R, C, L, V, I, D, G };

struct Device {
  std::string name;
  DevKind kind{DevKind::R};
  int n1{0};
  int n2{0};
  int nc1{0};  // for G: control +
  int nc2{0};  // for G: control -
  double value{0.0};
};

struct Netlist {
  std::vector<Device> devices;
  int max_node{0};
};

enum class IntegrateMode { Be, Trap };
enum class InitMode { DcOp, Uic };
enum class DampMode { Limit, Source };
enum class GminMode { Inject, Reject };
enum class ConvergeMode { Volt, Curr };
enum class DualLock { A, B };
enum class MidEvent { None, Reparam };

struct CaseMeta {
  std::string mode{"dc"};  // dc | tran
  IntegrateMode integrate{IntegrateMode::Be};
  InitMode init{InitMode::DcOp};
  DampMode damp{DampMode::Limit};
  GminMode gmin{GminMode::Inject};
  ConvergeMode converge{ConvergeMode::Volt};
  DualLock dual_lock{DualLock::A};
  MidEvent mid_event{MidEvent::None};
  double err_cap{1e-4};
  double kcl_cap{1e-6};
  double tstop{1e-3};
  double tstep{1e-5};
  double gmin_value{1e-12};
  int max_newton{40};
};

struct SolveReport {
  bool ok{false};
  double max_abs_err{0.0};
  double max_kcl{0.0};
  double err_cap{0.0};
  double kcl_cap{0.0};
  int newton_iters{0};
  std::string summary;
  std::vector<std::string> lines;
  std::vector<double> node_v;
  std::vector<double> branch_i;
};

}  // namespace voltmesh
