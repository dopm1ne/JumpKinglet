#pragma once

#include <cstdio>
#include <cstdlib>

// Test-only assertion: always evaluates its expression, even with NDEBUG.
// Variadic form also accepts braced initializer lists containing commas.
#define JK_CHECK(...) do { \
    if (!(__VA_ARGS__)) { \
        std::fprintf(stderr, "%s:%d: check failed: %s\n", \
                     __FILE__, __LINE__, #__VA_ARGS__); \
        std::exit(EXIT_FAILURE); \
    } \
} while (false)
