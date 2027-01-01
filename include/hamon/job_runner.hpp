#pragma once

#include <hamon/execution.hpp>
#include <hamon/job.hpp>
#include <hamon/resource_manager.hpp>
#include <hamon/runtime.hpp>

#include <cstddef>
#include <vector>

namespace hamon {

struct JobRunResult {
    bool succeeded{false};
    std::vector<Execution> executions;
};

// Local scheduler with bounded process concurrency. Dependencies must succeed
// before a task starts. On failure, no new tasks are launched; already-running
// tasks are allowed to finish and tasks not yet started are cancelled.
class JobRunner {
public:
    [[nodiscard]] JobRunResult run(const Job& job,
                                   const Runtime& runtime,
                                   ResourceManager& resources,
                                   ResourceBackend& backend,
                                   std::size_t max_parallelism = 1) const;
};

} // namespace hamon
