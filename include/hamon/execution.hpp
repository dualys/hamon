#pragma once

#include <hamon/process.hpp>
#include <hamon/resource_backend.hpp>

#include <optional>
#include <string>

namespace hamon {

enum class ExecutionState {
    pending,
    starting,
    running,
    succeeded,
    failed,
    cancelled
};

// A value describing one attempt. Task identity remains separate from this ID.
struct Execution {
    std::string id;
    std::string job_id;
    std::string task_id;
    ExecutionState state{ExecutionState::pending};
    std::optional<ProcessResult> result;
    std::optional<ResourceApplyReport> resources;
    std::string error;
};

} // namespace hamon
