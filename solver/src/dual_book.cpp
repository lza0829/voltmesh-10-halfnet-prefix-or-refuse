#include "voltmesh/dual_book.hpp"

namespace voltmesh {

Netlist pick_dual_netlist(const Netlist& a, const Netlist& b, DualLock lock) {
  return (lock == DualLock::B) ? b : a;
}

}  // namespace voltmesh
