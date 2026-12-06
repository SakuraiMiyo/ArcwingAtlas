#pragma once

#include <charconv>
#include <string_view>
#include <system_error>

namespace flight::routing::detail {
// Parse the entire token, rejecting overflow and inputs such as "1.5" or "2km".
inline bool parse_int(std::string_view token, int& result) {
    if (token.empty())
        return false;
    const char* end = token.data() + token.size();
    const auto [pos, error] = std::from_chars(token.data(), end, result);
    return error == std::errc{} && pos == end;
}
} // namespace flight::routing::detail
