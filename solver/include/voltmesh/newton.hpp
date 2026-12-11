#pragma once
#include "voltmesh/types.hpp"

namespace voltmesh {
SolveReport solve_dc(const Netlist& nl, const CaseMeta& meta);
}  // namespace voltmesh
