#pragma once

#include <hamon/resource.hpp>

#include <cstddef>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace hamon {

// Capacity values are supplied by the embedding application. Unknown capacity
// is represented by nullopt; the manager never guesses host limits.
struct ResourceCapacity {
    std::vector<unsigned> cpu_ids;
    std::optional<std::size_t> memory_budget_bytes;
    std::optional<unsigned> process_budget;
};

struct ResourceUsage {
    std::size_t reserved_memory_bytes{};
    unsigned reserved_processes{};
    std::size_t active_reservations{};
};

// Tracks runtime-local reservations only. It does not apply OS-level limits.
class ResourceManager {
public:
    explicit ResourceManager(ResourceCapacity capacity = {});

    // Reservation IDs must be unique until the reservation is released.
    // Throws std::invalid_argument for unsupported/invalid requests and
    // std::runtime_error when a known budget would be exceeded.
    void reserve(const std::string& reservation_id, const ResourceSet& request);
    [[nodiscard]] bool release(const std::string& reservation_id);

    [[nodiscard]] ResourceUsage usage() const;
    [[nodiscard]] const ResourceCapacity& capacity() const noexcept;

private:
    struct Reservation {
        std::size_t memory_bytes{};
        unsigned processes{};
    };

    ResourceCapacity capacity_;
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Reservation> reservations_;
    std::size_t reserved_memory_bytes_{};
    unsigned reserved_processes_{};
};

} // namespace hamon
