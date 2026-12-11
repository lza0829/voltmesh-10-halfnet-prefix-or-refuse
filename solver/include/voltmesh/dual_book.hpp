#pragma once
#include "voltmesh/types.hpp"
#include <string>

namespace voltmesh {
Netlist pick_dual_netlist(const Netlist& a, const Netlist& b, DualLock lock);
}  // namespace voltmesh
