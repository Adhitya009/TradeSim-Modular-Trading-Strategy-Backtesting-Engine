#pragma once

// GCC < 7 ships an incomplete C++17 standard library under MinGW.
// std::optional lives in <experimental/optional> instead of <optional>.
// This shim lets the rest of the codebase use std::optional and std::nullopt
// without caring about the compiler version.

#if defined(__GNUC__) && __GNUC__ < 7
#  include <experimental/optional>
   namespace std {
       template<typename T>
       using optional = std::experimental::optional<T>;
       constexpr auto nullopt = std::experimental::nullopt;
   }
#else
#  include <optional>
#endif
