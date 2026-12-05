#pragma once

#include <cstdlib>
#include <iostream>
#include <source_location>

// Keep assertions active in Release as well as Debug.
inline void check(bool ok, std::source_location loc = std::source_location::current()) {
    if (!ok) {
        std::cerr << "Check failed at " << loc.file_name() << ':' << loc.line() << '\n';
        std::exit(EXIT_FAILURE);
    }
}
