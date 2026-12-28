/**
 * @author yangliang
 * @copyright Copyright (c) 2025 yangliang All rights reserved.
 */
/**
 * Solution to exercise 1: count the number of Names.
 *
 * Counting is a client concern, not part of Name / Number / Seq — data structures only hold data.
 */
#if !defined(START_UP_COUNTER_H)
#define START_UP_COUNTER_H

#include <cstddef>

#include "sexp/SimpleSexpr.h"

namespace plp {

std::size_t countNames(const SimpleSexpr& ss);

}  // namespace plp

#endif
