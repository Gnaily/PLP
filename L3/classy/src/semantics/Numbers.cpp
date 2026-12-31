#include "classy/include/semantics/Numbers.h"

#include <cmath>

namespace l3::classy {

bool areBasicallyEqual(double a, double b) { return std::fabs(a - b) < kEpsilon; }

double compareSame(double a, double b) { return areBasicallyEqual(a, b) ? 0.0 : 1.0; }

}
