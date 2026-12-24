#pragma once

// Folly's own version declares the POSIX types that MSVC lacks, which clash with MinGW's.

#include <sys/types.h>

using uid_t = int;
using gid_t = int;
