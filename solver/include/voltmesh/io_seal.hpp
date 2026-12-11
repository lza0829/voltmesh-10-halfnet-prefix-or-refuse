#pragma once
#include "voltmesh/types.hpp"
#include <string>

namespace voltmesh {
Netlist load_netlist(const std::string& path);
CaseMeta load_meta(const std::string& path);
std::vector<double> load_vector(const std::string& path);
void save_vector(const std::vector<double>& v, const std::string& path);
void save_waveform(const std::vector<double>& t, const std::vector<std::vector<double>>& nodes,
                   const std::string& path);
}  // namespace voltmesh
