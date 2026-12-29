/**
 * @author yangliang
 * @copyright Copyright (c) 2026 yangliang. All rights reserved.
 */
/**
 * Numeric comparisons for Bare Bones live here. Any place that decides whether
 * two values are the same must use these functions, not raw ==.
 *
 * IEEE doubles are approximations of real numbers, so equality is |a-b| < epsilon.
 * This single epsilon is shared by if0/while0 ("n is basically 0.0") and ==.
 */
#if !defined(L1_CSK_NUMBERS_H)
#define L1_CSK_NUMBERS_H

namespace csk {

/* 1e-9: literals are at most 7 chars, no exponent, and at most one decimal digit,
 * so the smallest writable positive is 0.1. Epsilon is far below it. */
constexpr double kEpsilon = 1e-9;

/* |a - b| < kEpsilon.
 * NaN compares false with anything (including NaN) because fabs(NaN) < epsilon
 * is false; division by basically 0.0 is already a run-time error. */
bool areBasicallyEqual(double a, double b);

/* Equal gives 0.0, different gives 1.0.
 * Bare Bones has no booleans; equality is encoded as 0.0 so that
 * (if0 (x == y) A B) means "equal => A". */
double compareSame(double a, double b);

}  // namespace csk

#endif
