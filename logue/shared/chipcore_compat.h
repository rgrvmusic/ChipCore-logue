// GCC 6.5 (the logue SDK toolchain) has no std::clamp. ChipCore's core is
// otherwise C++14-compatible after the header edits in core/.
#pragma once

#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ < 7
#include <algorithm>
namespace std {
template <class T>
constexpr const T& clamp(const T& v, const T& lo, const T& hi) {
  return v < lo ? lo : hi < v ? hi : v;
}
}
#endif
