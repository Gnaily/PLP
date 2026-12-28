/**
 * @author yangliang
 * @copyright Copyright (c) 2025 yangliang All rights reserved.
 */
#include "sexp/Counter.h"

namespace plp {

std::size_t countNames(const SimpleSexpr& ss) {
  switch (ss.type()) {
  case NAME:
    return 1;
  case NUMBER:
    return 0;
  case SEQ: {
    std::size_t count = 0;
    for (const auto& item : static_cast<const Seq&>(ss).items()) count += countNames(*item);
    return count;
  }
  }
  return 0;
}

}  // namespace plp
