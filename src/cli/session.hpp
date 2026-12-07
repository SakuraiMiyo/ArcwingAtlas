#pragma once

#include "flight/routing/network.hpp"

#include <iosfwd>

namespace flight::cli {
struct Options {
    bool batch{};
    bool echo{};
};

// Each invocation has a private working copy. reset restores the initial snapshot.
void run(const routing::Network& initial, const Options& options, std::istream& in,
         std::ostream& out);
} // namespace flight::cli
