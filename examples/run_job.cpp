#include <hamon/job_runner.hpp>
#include <hamon/resource_backend_posix.hpp>

#include <iostream>

int main() {
    hamon::Job job("demo-job");

    // Deliberately declare the dependent task first: the runner must resolve
    // readiness from dependencies, not rely on declaration order.
    job.add_task({
        .id = "finalize",
        .name = "Finalize",
        .process = {.executable = "echo", .arguments = {"Finalize"}},
        .resources = {},
        .dependencies = {"prepare", "compute"}
    });
    job.add_task({
        .id = "prepare",
        .name = "Prepare",
        .process = {.executable = "echo", .arguments = {"Prepare"}},
        .resources = {},
        .dependencies = {}
    });
    job.add_task({
        .id = "compute",
        .name = "Compute",
        .process = {.executable = "echo", .arguments = {"Compute"}},
        .resources = {},
        .dependencies = {}
    });

    hamon::Runtime runtime;
    hamon::ResourceManager resources;
    hamon::PosixResourceBackend backend;
    hamon::JobRunner runner;

    // Up to two independent processes may run at the same time.
    const auto result = runner.run(job, runtime, resources, backend, 2);
    for (const auto& execution : result.executions) {
        std::cout << execution.task_id << ": ";
        switch (execution.state) {
        case hamon::ExecutionState::succeeded: std::cout << "succeeded"; break;
        case hamon::ExecutionState::failed: std::cout << "failed"; break;
        case hamon::ExecutionState::cancelled: std::cout << "cancelled"; break;
        default: std::cout << "unexpected state"; break;
        }
        if (!execution.error.empty()) {
            std::cout << " (" << execution.error << ')';
        }
        std::cout << '\n';
    }

    return result.succeeded ? 0 : 1;
}
