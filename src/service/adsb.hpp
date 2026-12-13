#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace flight {
using Json = nlohmann::json;

// Pure parsing and validation can be tested without spending any network quota.
std::string query_path(std::string kind, std::string value);
Json normalize(const Json& data);
Json fetch_live(const std::string& path);
Json status(const std::string& number, const std::string& date);
} // namespace flight
