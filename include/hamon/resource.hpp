#pragma once

#include <cstddef>
#include <optional>
#include <vector>

namespace hamon {

// Constraints are declarations, not claims that the OS has enforced them.
struct ResourceSet {
    std::vector<unsigned> cpu_affinity;
    std::optional<std::size_t> memory_limit_bytes;
    std::optional<unsigned> process_limit;

    // Rejects contradictory or malformed declarations.
    void validate() const;
};

} // namespace hamon
