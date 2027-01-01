#include <hamon/resource_manager.hpp>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace hamon {

ResourceManager::ResourceManager(ResourceCapacity capacity)
    : capacity_(std::move(capacity)) {
    std::unordered_set<unsigned> unique;
    for (const auto cpu : capacity_.cpu_ids) {
        if (!unique.insert(cpu).second) {
            throw std::invalid_argument("CPU capacity contains duplicate CPU IDs");
        }
    }
}

void ResourceManager::reserve(const std::string& reservation_id,
                              const ResourceSet& request) {
    if (reservation_id.empty()) {
        throw std::invalid_argument("Reservation ID must not be empty");
    }
    request.validate();

    std::lock_guard lock(mutex_);
    if (reservations_.contains(reservation_id)) {
        throw std::invalid_argument("Duplicate reservation ID: " + reservation_id);
    }

    if (!request.cpu_affinity.empty()) {
        if (capacity_.cpu_ids.empty()) {
            throw std::invalid_argument("CPU capacity is unknown; affinity cannot be validated");
        }
        for (const auto cpu : request.cpu_affinity) {
            if (std::find(capacity_.cpu_ids.begin(), capacity_.cpu_ids.end(), cpu) ==
                capacity_.cpu_ids.end()) {
                throw std::invalid_argument("Requested CPU ID is outside declared capacity");
            }
        }
    }

    const std::size_t memory = request.memory_limit_bytes.value_or(0);
    const unsigned processes = request.process_limit.value_or(0);

    if (memory > 0 && capacity_.memory_budget_bytes) {
        if (memory > *capacity_.memory_budget_bytes -
                         std::min(reserved_memory_bytes_, *capacity_.memory_budget_bytes)) {
            throw std::runtime_error("Memory reservation exceeds available budget");
        }
    }
    if (processes > 0 && capacity_.process_budget) {
        if (reserved_processes_ > *capacity_.process_budget ||
            processes > *capacity_.process_budget - reserved_processes_) {
            throw std::runtime_error("Process reservation exceeds available budget");
        }
    }

    reservations_.emplace(reservation_id, Reservation{memory, processes});
    reserved_memory_bytes_ += memory;
    reserved_processes_ += processes;
}

bool ResourceManager::release(const std::string& reservation_id) {
    std::lock_guard lock(mutex_);
    const auto it = reservations_.find(reservation_id);
    if (it == reservations_.end()) {
        return false;
    }
    reserved_memory_bytes_ -= it->second.memory_bytes;
    reserved_processes_ -= it->second.processes;
    reservations_.erase(it);
    return true;
}

ResourceUsage ResourceManager::usage() const {
    std::lock_guard lock(mutex_);
    return {reserved_memory_bytes_, reserved_processes_, reservations_.size()};
}

const ResourceCapacity& ResourceManager::capacity() const noexcept {
    return capacity_;
}

} // namespace hamon
