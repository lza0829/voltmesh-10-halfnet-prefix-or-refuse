#pragma once
#include "voltmesh/types.hpp"
#include <string>
#include <vector>

namespace voltmesh {
struct BatchItem {
  std::string name;
  bool ok{false};
  std::string note;
};
struct BatchReport {
  bool ok{false};
  std::string summary;
  std::vector<BatchItem> items;
};
}  // namespace voltmesh
