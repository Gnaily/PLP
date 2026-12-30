/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Numeric comparisons for Core values.
 *
 * Floating-point values are compared by distance (epsilon), not with ==.
 * The same epsilon is used for if0/while0 "basically 0.0" checks and equality expressions.
 */
#if !defined(L2_CESK_NUMBERS_H)
#define L2_CESK_NUMBERS_H

namespace l2 {

/* Small enough to separate distinct representable literals used by this language. */
constexpr double kEpsilon = 1e-9;

/* Returns true when |a - b| < kEpsilon. NaN is never equal to anything. */
bool areBasicallyEqual(double a, double b);

/* Encodes equality as a numeric value: 0.0 for equal, 1.0 for not equal. */
double compareSame(double a, double b);

}  // namespace l2

#endif
