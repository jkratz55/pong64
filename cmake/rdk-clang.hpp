#pragma once

// RDK's n64sys.h declares this twice, first outside and then inside extern "C".
// Set its linkage before Clang parses the SDK. The ROM build uses GCC directly.
extern "C" int __boot_consoletype;
