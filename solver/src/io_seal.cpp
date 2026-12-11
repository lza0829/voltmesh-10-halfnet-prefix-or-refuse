#include "voltmesh/io_seal.hpp"
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace voltmesh {
namespace {

std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
  while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
  return s.substr(a, b - a);
}

DevKind parse_kind(char c) {
  switch (c) {
    case 'R': case 'r': return DevKind::R;
    case 'C': case 'c': return DevKind::C;
    case 'L': case 'l': return DevKind::L;
    case 'V': case 'v': return DevKind::V;
    case 'I': case 'i': return DevKind::I;
    case 'D': case 'd': return DevKind::D;
    case 'G': case 'g': return DevKind::G;
    default: throw std::runtime_error(std::string("unknown device ") + c);
  }
}

}  // namespace

Netlist load_netlist(const std::string& path) {
  std::ifstream in(path);
  if (!in) throw std::runtime_error("cannot open netlist: " + path);
  Netlist nl;
  std::string line;
  while (std::getline(in, line)) {
    line = trim(line);
    if (line.empty() || line[0] == '*' || line[0] == '#') continue;
    if (line.size() >= 4 && (line.rfind(".end", 0) == 0 || line.rfind(".END", 0) == 0)) break;
    std::istringstream iss(line);
    Device d;
    iss >> d.name;
    if (d.name.empty()) continue;
    d.kind = parse_kind(d.name[0]);
    if (d.kind == DevKind::G) {
      iss >> d.n1 >> d.n2 >> d.nc1 >> d.nc2 >> d.value;
    } else if (d.kind == DevKind::D) {
      iss >> d.n1 >> d.n2;
      d.value = 1e-14;  // Is default
      double tmp;
      if (iss >> tmp) d.value = tmp;
    } else {
      iss >> d.n1 >> d.n2 >> d.value;
    }
    nl.devices.push_back(d);
    nl.max_node = std::max(nl.max_node, std::max(d.n1, d.n2));
    if (d.kind == DevKind::G) {
      nl.max_node = std::max(nl.max_node, std::max(d.nc1, d.nc2));
    }
  }
  return nl;
}

CaseMeta load_meta(const std::string& path) {
  CaseMeta m;
  std::ifstream in(path);
  if (!in) return m;
  std::string key;
  while (in >> key) {
    if (key == "mode") in >> m.mode;
    else if (key == "integrate") {
      std::string v; in >> v;
      m.integrate = (v == "trap") ? IntegrateMode::Trap : IntegrateMode::Be;
    } else if (key == "init") {
      std::string v; in >> v;
      m.init = (v == "uic") ? InitMode::Uic : InitMode::DcOp;
    } else if (key == "damp") {
      std::string v; in >> v;
      m.damp = (v == "source") ? DampMode::Source : DampMode::Limit;
    } else if (key == "gmin") {
      std::string v; in >> v;
      m.gmin = (v == "reject") ? GminMode::Reject : GminMode::Inject;
    } else if (key == "converge") {
      std::string v; in >> v;
      m.converge = (v == "curr") ? ConvergeMode::Curr : ConvergeMode::Volt;
    } else if (key == "dual_lock") {
      std::string v; in >> v;
      m.dual_lock = (v == "b") ? DualLock::B : DualLock::A;
    } else if (key == "mid_event") {
      std::string v; in >> v;
      m.mid_event = (v == "reparam") ? MidEvent::Reparam : MidEvent::None;
    } else if (key == "err_cap") in >> m.err_cap;
    else if (key == "kcl_cap") in >> m.kcl_cap;
    else if (key == "tstop") in >> m.tstop;
    else if (key == "tstep") in >> m.tstep;
    else if (key == "gmin_value") in >> m.gmin_value;
    else if (key == "max_newton") in >> m.max_newton;
    else {
      std::string skip; in >> skip;
    }
  }
  return m;
}

std::vector<double> load_vector(const std::string& path) {
  std::ifstream in(path);
  std::vector<double> v;
  double x;
  while (in >> x) v.push_back(x);
  return v;
}

void save_vector(const std::vector<double>& v, const std::string& path) {
  std::ofstream out(path);
  for (size_t i = 0; i < v.size(); ++i) {
    out << v[i];
    if (i + 1 < v.size()) out << "\n";
  }
  if (!v.empty()) out << "\n";
}

void save_waveform(const std::vector<double>& t, const std::vector<std::vector<double>>& nodes,
                   const std::string& path) {
  std::ofstream out(path);
  out << "t";
  if (!nodes.empty()) {
    for (size_t n = 1; n < nodes[0].size(); ++n) out << ",n" << n;
  }
  out << "\n";
  for (size_t i = 0; i < t.size(); ++i) {
    out << t[i];
    for (size_t n = 1; n < nodes[i].size(); ++n) out << "," << nodes[i][n];
    out << "\n";
  }
}

}  // namespace voltmesh
