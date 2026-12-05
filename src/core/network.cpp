#include "flight/routing/network.hpp"

#include <algorithm>
#include <utility>

namespace flight::routing {
namespace {
bool valid_id(const std::string& id) {
    return !id.empty() && id.size() <= 32 && std::ranges::all_of(id, [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
               c == '-' || c == '_';
    });
}
} // namespace

bool Network::add_airport(const std::string& code) {
    if (code.size() != 3 || !std::ranges::all_of(code, [](char c) { return c >= 'A' && c <= 'Z'; }))
        return false;
    return outgoing_.try_emplace(code).second;
}

bool Network::add_flight(Flight f) {
    if (!valid_id(f.id) || f.from == f.to || !contains(f.from) || !contains(f.to) || f.km <= 0 ||
        f.minutes <= 0)
        return false;

    auto& ids = outgoing_.at(f.from);
    const auto key = f.id;
    auto [it, inserted] = flights_.try_emplace(key, std::move(f));
    if (!inserted)
        return false;
    // 两个索引必须同步。邻接表分配失败时撤销航班记录。
    try {
        ids.push_back(key);
    } catch (...) {
        flights_.erase(it);
        throw;
    }
    return true;
}

bool Network::remove_flight(std::string id) {
    auto it = flights_.find(id);
    if (it == flights_.end())
        return false;
    std::erase(outgoing_.at(it->second.from), id);
    flights_.erase(it);
    return true;
}

bool Network::remove_airport(std::string code) {
    if (!outgoing_.erase(code))
        return false;
    // 清理所有入边的编号，再统一删除相关航班。孤立机场也保留自己的空邻接表。
    for (auto& [origin, ids] : outgoing_) {
        std::erase_if(ids, [&](const std::string& id) { return flights_.at(id).to == code; });
    }
    std::erase_if(flights_, [&](const auto& entry) {
        return entry.second.from == code || entry.second.to == code;
    });
    return true;
}

bool Network::contains(const std::string& code) const { return outgoing_.contains(code); }

std::vector<std::string> Network::airports() const {
    std::vector<std::string> codes;
    codes.reserve(outgoing_.size());
    for (const auto& entry : outgoing_)
        codes.push_back(entry.first);
    std::ranges::sort(codes);
    return codes;
}

const Network::Outgoing& Network::outgoing(const std::string& code) const {
    return outgoing_.at(code);
}

const Flight& Network::flight(const std::string& id) const { return flights_.at(id); }

} // namespace flight::routing
