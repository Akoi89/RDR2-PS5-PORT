// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 theghostonline
//
// The parts of the C++ library the launcher needs, built in: the app doesn't link the library itself.
#include <cstdlib>
#include <string>

_LIBCPP_BEGIN_NAMESPACE_STD
template class basic_string<char>;
template string operator+(const char*, const string&);
[[noreturn]] void __libcpp_verbose_abort(const char*, ...) { std::abort(); }
_LIBCPP_END_NAMESPACE_STD
