#include <cxxabi.h>
#include <folly/lang/Exception.h>
#include <folly/lang/New.h>
#include <unwind.h>

#include <atomic>
#include <cassert>
#include <cstring>

// Folly expects the MSVC runtime's exceptions on Windows. MinGW has libc++abi's, which
// Folly's code for other platforms reads.
#undef _WIN32
#include "thirdparty/folly/folly/lang/Exception.cpp"
