#pragma once

#include "flight/routing/network.hpp"

#include <iosfwd>

namespace flight::routing {

// A malformed row throws std::runtime_error with its line number. No partial graph escapes.
[[nodiscard]] Network read_network(std::istream& input);
[[nodiscard]] Network sample_network();
[[nodiscard]] Network hefei_network();

} // namespace flight::routing
