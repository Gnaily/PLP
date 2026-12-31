/**
 * All numeric comparisons go through these helpers; do not compare doubles with `==`
 * directly (object equality uses identity).
 *
 * Literals are at most 7 characters without exponent syntax, and the smallest positive
 * literal is .000001, so epsilon 1e-9 keeps distinct literals unequal.
 * Shared by if0/while0 zero tests and comparison expressions.
 */
#if !defined(L3_CLASSY_NUMBERS_H)
#define L3_CLASSY_NUMBERS_H

namespace l3::classy {

constexpr double kEpsilon = 1e-9;

bool areBasicallyEqual(double a, double b);

/* Returns 0.0 when basically equal, 1.0 otherwise (0.0 is "true" in Classy). */
double compareSame(double a, double b);

}

#endif
