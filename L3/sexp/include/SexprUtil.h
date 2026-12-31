/**
 * Shared helpers for AST parsers built on S-expressions.
 */
#if !defined(L3_SEXP_SEXPR_UTIL_H)
#define L3_SEXP_SEXPR_UTIL_H

#include <cstddef>
#include <memory>
#include <string>

#include "sexp/include/SimpleSexpr.h"

namespace l3 {

const Seq& asSeq(const SimpleSexpr& item, const std::string& place);
const std::string& nameAt(const Seq& item, std::size_t index, const std::string& place);
bool isForm(const SimpleSexpr& item, const char* head);
std::unique_ptr<SimpleSexpr> cloneSexpr(const SimpleSexpr& item);

}

#endif
