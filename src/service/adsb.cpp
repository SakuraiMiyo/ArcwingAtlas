#include "adsb.hpp"

#include <chrono>
#include <curl/curl.h>
#include <map>
#include <memory>
#include <mutex>
#include <regex>
#include <stdexcept>

namespace flight {
std::string query_path(std::string kind, std::string value) {
    static const std::regex hex("[0-9A-Fa-f]{6}"), name("[A-Za-z0-9-]{2,10}");
    if ((kind == "icao" && std::regex_match(value, hex)) ||
        ((kind == "reg" || kind == "callsign") && std::regex_match(value, name))) {
        return "/" + kind + "/" + value;
    }
    throw std::invalid_argument("请检查机场、呼号、注册号或六位 ICAO24 地址");
}

Json normalize(const Json& data) {
    if (!data.contains("ac") || !data.at("ac").is_array())
        throw std::runtime_error("missing ac");
    Json items = Json::array();
    for (const auto& ac : data.at("ac")) {
        if (!ac.is_object() || !ac.contains("hex") || !ac.at("hex").is_string())
            continue;
        auto get = [&](const char* key) { return ac.value(key, Json(nullptr)); };
        auto name = get("flight");
        std::string call = name.is_string() ? name.get<std::string>() : "";
        call.erase(call.find_last_not_of(' ') + 1);
        if (call.empty())
            call = ac.at("hex").get<std::string>();
        items.push_back({{"id", get("hex")},
                         {"number", call},
                         {"lat", get("lat")},
                         {"lon", get("lon")},
                         {"altitudeFt", get("alt_baro")},
                         {"speedKt", get("gs")},
                         {"registration", get("r")},
                         {"model", get("t")},
                         {"ageSeconds", get("seen_pos")},
                         {"positionSource", get("type")}});
    }
    return {{"source", "adsb.lol"},
            {"observedAtMs", data.value("now", Json(nullptr))},
            {"items", items}};
}

namespace {
size_t append(char* block, size_t size, size_t count, void* dest) {
    auto& buffer = *static_cast<std::string*>(dest);
    if (size * count > 4 * 1024 * 1024 - buffer.size())
        return 0;
    buffer.append(block, size * count);
    return size * count;
}
} // namespace

static Json get_remote(const std::string& path, const char* token) {
    using namespace std::chrono;
    using Clock = steady_clock;
    // Single-flight for a small personal service. No simulation or health request takes this lock.
    static std::mutex mutex;
    static std::map<std::string, std::pair<Clock::time_point, Json>> cache;
    static Clock::time_point next{};
    std::lock_guard guard(mutex);
    const auto now = Clock::now();
    std::erase_if(cache, [&](const auto& item) { return item.second.first <= now; });
    if (cache.contains(path))
        return cache.at(path).second;
    if (now < next)
        throw std::length_error("请求较频繁，请稍后重试");
    next = now + 3s;
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> http(curl_easy_init(), curl_easy_cleanup);
    if (!http)
        throw std::runtime_error("curl init");
    std::string body;
    const std::string url =
        (token ? "https://api.lufthansa.com/v1" : "https://api.adsb.lol/v2") + path;
    std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(
        curl_slist_append(nullptr, "Accept: application/json"), curl_slist_free_all);
    curl_easy_setopt(http.get(), CURLOPT_HTTPHEADER, headers.get());
    if (token) {
        curl_easy_setopt(http.get(), CURLOPT_HTTPAUTH, CURLAUTH_BEARER);
        curl_easy_setopt(http.get(), CURLOPT_XOAUTH2_BEARER, token);
    }
    curl_easy_setopt(http.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(http.get(), CURLOPT_WRITEFUNCTION, append);
    curl_easy_setopt(http.get(), CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(http.get(), CURLOPT_TIMEOUT, 12L);
    curl_easy_setopt(http.get(), CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(http.get(), CURLOPT_USERAGENT, "FlightRouting/1.1 (personal coursework)");
    curl_easy_setopt(http.get(), CURLOPT_ACCEPT_ENCODING, "gzip");
    const auto status = curl_easy_perform(http.get());
    long code = 0;
    curl_easy_getinfo(http.get(), CURLINFO_RESPONSE_CODE, &code);
    if (code == 429) {
        next = Clock::now() + 60s;
        throw std::length_error("上游额度或速率受限，请稍后再试");
    }
    if (status != CURLE_OK || code != 200)
        throw std::runtime_error("upstream unavailable");
    Json result = Json::parse(body);
    if (token) {
        auto flights = result.at("FlightStatusResource").at("Flights").at("Flight");
        if (flights.is_object())
            flights = Json::array({flights});
        result = {{"source", "Lufthansa"}, {"items", flights}};
    } else
        result = normalize(result);
    cache[path] = {Clock::now() + 90s, result};
    result["cached"] = false;
    cache.at(path).second["cached"] = true;
    return result;
}
Json fetch_live(const std::string& path) { return get_remote(path, nullptr); }
Json status(const std::string& number, const std::string& date) {
    if (!std::regex_match(number, std::regex("[A-Z0-9]{2}[0-9]{1,4}")) ||
        !std::regex_match(date, std::regex("[0-9]{4}-[0-9]{2}-[0-9]{2}")))
        throw std::invalid_argument("请输入航班号与出发地日期");
    const auto token = std::getenv("FLIGHT_LH_TOKEN");
    if (!token || !*token)
        throw std::logic_error("尚未配置航司访问令牌，可查询 ADS-B 实时观测或模拟航段");
    return get_remote("/operations/flightstatus/" + number + "/" + date, token);
}
} // namespace flight
