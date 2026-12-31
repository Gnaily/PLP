/**
 * Shared helpers for command-line entry points.
 */
#if !defined(L3_APPS_CLI_H)
#define L3_APPS_CLI_H

#include <iostream>
#include <string>

namespace l3::cli {

inline std::string readAll(std::istream& in) {
  std::string text;
  std::string line;
  while (std::getline(in, line)) {
    text += line + "\n";
  }
  return text;
}

inline void report(const std::string& verdict) { std::cout << verdict << "\n"; }

inline void reportDetail(const std::string& verdict, const std::string& detail) {
  std::cerr << verdict << ": " << detail << "\n";
  report(verdict);
}

}

#endif
