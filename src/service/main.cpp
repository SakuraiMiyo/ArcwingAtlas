#include "catalog.hpp"
#include <charconv>
#include <cstdlib>
#include <curl/curl.h>
#include <httplib.h>
#include <iostream>
#include <stdexcept>

namespace {
using flight::Json;
using Request = httplib::Request;
using Response = httplib::Response;
void reply(Response& res, const Json& body, int status = 200) {
    res.status = status;
    res.set_header("Cache-Control", "no-store");
    res.set_content(body.dump(-1, ' ', false, Json::error_handler_t::replace),
                    "application/json; charset=utf-8");
}

int integer(const std::string& s) {
    int n{};
    auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), n);
    if (ec != std::errc{} || p != s.data() + s.size())
        throw std::invalid_argument("数字参数错误");
    return n;
}
std::string field(const Request& req, const std::string& name, std::string fallback = "") {
    return req.has_param(name) ? req.get_param_value(name) : fallback;
}

Json query(const flight::Catalog& data, const Request& r) {
    using namespace flight::routing;
    if (r.path == "/api/health")
        return data.health();
    if (r.path == "/api/airports")
        return data.search(field(r, "q"));
    if (r.path == "/api/route") {
        Query q{field(r, "from"), field(r, "to"), integer(field(r, "k", "2"))};
        auto metric = field(r, "metric", "time"), mode = field(r, "mode", "plan");
        if (metric == "km")
            q.metric = Metric::distance;
        else if (metric != "time")
            throw std::invalid_argument("未知权重");
        if (mode == "via")
            q.mode = Mode::via;
        else if (mode == "recommend")
            q.mode = Mode::recommend;
        else if (mode != "plan")
            throw std::invalid_argument("未知查询方式");
        q.via = field(r, "via");
        return data.route(field(r, "network", "world"), q, integer(field(r, "limit", "0")));
    }
    if (r.path == "/api/simulation")
        return data.simulation(field(r, "id"), integer(field(r, "elapsed", "0")));
    if (r.get_header_value("X-Flight-Client") != "web")
        throw std::invalid_argument("请在网站中手动发起实时查询");
    if (r.path == "/api/status")
        return flight::status(field(r, "number"), field(r, "date"));
    auto kind = field(r, "kind"), value = field(r, "value");
    return flight::fetch_live(kind == "area" ? data.area(value) : flight::query_path(kind, value));
}
} // namespace

int main(int argc, char** argv) try {
    if (argc < 3 || argc > 5) {
        std::cerr << "flight_server DATABASE WEB_ROOT [PORT] [--container]\n";
        return 1;
    }
    const int port = argc >= 4 ? integer(argv[3]) : 8820;
    if (port < 1 || port > 65535)
        return 1;
    const char* host = argc == 5 && std::string(argv[4]) == "--container" ? "0.0.0.0" : "127.0.0.1";
    const flight::Catalog catalog(argv[1]);
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
        return 2;
    httplib::Server server;
    server.new_task_queue = [] { return new httplib::ThreadPool(6); };
    server.set_payload_max_length(16384);
    server.set_default_headers(
        {{"X-Content-Type-Options", "nosniff"},
         {"Referrer-Policy", "no-referrer"},
         {"Content-Security-Policy",
          "default-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; object-src "
          "'none'; frame-ancestors 'none'; base-uri 'none'"}});
    server.Get("/api/(health|airports|route|positions|simulation|status)",
               [&](const Request& r, Response& res) {
                   try {
                       reply(res, query(catalog, r));
                   } catch (const std::invalid_argument& e) {
                       reply(res, {{"error", e.what()}}, 400);
                   } catch (const std::length_error& e) {
                       reply(res, {{"error", e.what()}}, 429);
                   } catch (const std::logic_error& e) {
                       reply(res, {{"error", e.what()}}, 503);
                   } catch (const std::exception&) {
                       reply(res, {{"error", "上游暂不可用或数据读取失败，请稍后重试"}}, 502);
                   }
               });
    if (!server.set_mount_point("/", argv[2]))
        throw std::runtime_error("invalid web root");
    std::cout << "FlightRouting http://" << host << ":" << port << "  Ctrl+C to stop" << std::endl;
    bool ok = server.listen(host, port);
    curl_global_cleanup();
    if (!ok)
        throw std::runtime_error("port unavailable");
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
