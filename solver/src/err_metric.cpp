#include "voltmesh/err_metric.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace voltmesh {

SolveReport compare_vectors(const std::vector<double>& got, const std::vector<double>& ref,
                            double err_cap, const std::string& label) {
  SolveReport r;
  r.err_cap = err_cap;
  size_t n = std::min(got.size(), ref.size());
  double mx = 0.0;
  for (size_t i = 0; i < n; ++i) mx = std::max(mx, std::fabs(got[i] - ref[i]));
  if (got.size() != ref.size()) mx = std::max(mx, 1.0);
  r.max_abs_err = mx;
  r.ok = mx <= err_cap;
  std::ostringstream oss;
  oss << label << (r.ok ? "过帽" : "超帽");
  r.summary = oss.str();
  r.lines.push_back("最大偏差=" + std::to_string(mx));
  r.lines.push_back("误差帽=" + std::to_string(err_cap));
  return r;
}

}  // namespace voltmesh
