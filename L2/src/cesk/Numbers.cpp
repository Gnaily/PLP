/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
#include "cesk/Numbers.h"

#include <cmath>

namespace l2 {

bool areBasicallyEqual(double a, double b) { return std::fabs(a - b) < kEpsilon; }

double compareSame(double a, double b) { return areBasicallyEqual(a, b) ? 0.0 : 1.0; }

}  // namespace l2
