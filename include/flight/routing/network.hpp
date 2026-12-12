#pragma once

#include <cstddef>
#include <functional>
#include <list>
#include <string>
#include <unordered_map>
#include <vector>

namespace flight::routing {

// The id identifies one directed edge, not a recurring airline flight number.
struct Flight {
    std::string id;
    std::string from;
    std::string to;
    int km{};
    int minutes{};
};

using EdgeFilter = std::function<bool(const Flight&)>;

class Network {
  public:
    // Invalid input or an existing key returns false without changing the graph.
    [[nodiscard]] bool add_airport(const std::string& code);
    [[nodiscard]] bool remove_airport(std::string code);
    [[nodiscard]] bool add_flight(Flight flight);
    [[nodiscard]] bool remove_flight(std::string id);

    [[nodiscard]] bool contains(const std::string& code) const;
    [[nodiscard]] std::vector<std::string> airports() const;
    [[nodiscard]] std::size_t flight_count() const noexcept { return flights_.size(); }

    // Borrowed views are for queries only. Unknown keys throw std::out_of_range.
    // Keep one node per outbound flight, including parallel flights.
    using Outgoing = std::list<std::string>;
    [[nodiscard]] const Outgoing& outgoing(const std::string& code) const;
    [[nodiscard]] const Flight& flight(const std::string& id) const;

  private:
    std::unordered_map<std::string, Outgoing> outgoing_;
    std::unordered_map<std::string, Flight> flights_;
};

} // namespace flight::routing
