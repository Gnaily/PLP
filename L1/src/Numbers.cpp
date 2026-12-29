/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "csk/Numbers.h"

#include <cmath>

namespace csk {

bool areBasicallyEqual(double a, double b) { return std::fabs(a - b) < kEpsilon; }

double compareSame(double a, double b) {
  return areBasicallyEqual(a, b) ? 0.0 : 1.0;
}

}  // namespace csk
