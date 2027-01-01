#pragma once

#include <hamon/resource.hpp>

#include <string>

namespace hamon {

// A backend reports the outcome for each requested constraint. "enforced"
// means the operating system accepted the operation; it is not a promise that
// the constraint was active before this call.
enum class ResourceApplyStatus {
    not_requested,
    enforced,
    unsupported,
    failed
};

struct ResourceConstraintResult {
    ResourceApplyStatus status{ResourceApplyStatus::not_requested};
    std::string message;
};

struct ResourceApplyReport {
    ResourceConstraintResult cpu_affinity;
    ResourceConstraintResult memory_limit;
    ResourceConstraintResult process_limit;

    [[nodiscard]] bool all_requested_enforced() const noexcept {
        const auto acceptable = [](ResourceApplyStatus status) {
            return status == ResourceApplyStatus::not_requested ||
                   status == ResourceApplyStatus::enforced;
        };
        return acceptable(cpu_affinity.status) &&
               acceptable(memory_limit.status) &&
               acceptable(process_limit.status);
    }
};

// OS integration boundary. Implementations must not report "enforced" unless
// the relevant OS operation succeeded. This API applies constraints to an
// already-created process; callers must account for the startup race and must
// not describe it as enforcement from process entry.
class ResourceBackend {
public:
    virtual ~ResourceBackend() = default;

    [[nodiscard]] virtual ResourceApplyReport apply(
        int process_id, const ResourceSet& request) = 0;
};

} // namespace hamon
