#include "voltmesh/mid_event.hpp"

namespace voltmesh {

void apply_mid_event(Netlist& nl, MidEvent ev) {
  if (ev == MidEvent::None) return;
  // reparam: scale first resistor by 0.5 — observable divergence for fork tests
  for (auto& d : nl.devices) {
    if (d.kind == DevKind::R) {
      d.value *= 0.5;
      break;
    }
  }
}

}  // namespace voltmesh
