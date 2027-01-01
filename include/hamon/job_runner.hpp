#pragma once

#include <hamon/execution.hpp>
#include <hamon/job.hpp>
#include <hamon/resource_manager.hpp>
#include <hamon/runtime.hpp>

#include <vector>

namespace hamon {

struct JobRunResult {
    bool succeeded{false};
    std::vector<Execution> executions;
};

// Sequential local scheduler. Dependencies must succeed before a task starts.
// The first failed task stops the job; tasks not yet started are cancelled.
class JobRunner {
public:
    [[nodiscard]] JobRunResult run(const Job& job,
                                   const Runtime& runtime,
                                   ResourceManager& resources,
                                   ResourceBackend& backend) const;
};

} // namespace hamon
