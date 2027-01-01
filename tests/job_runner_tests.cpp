#include <hamon/job_runner.hpp>
#include <hamon/resource_backend_posix.hpp>

#include <cassert>
#include <chrono>
#include <stdexcept>
#include <string>

int main() {
    hamon::Runtime runtime;
    hamon::ResourceManager resources;
    hamon::PosixResourceBackend backend;
    hamon::JobRunner runner;

    hamon::Job job("dependency-order");
    job.add_task({
        .id = "finish", .name = "Finish",
        .process = {.executable = "true"},
        .resources = {}, .dependencies = {"left", "right"}
    });
    job.add_task({
        .id = "left", .name = "Left",
        .process = {.executable = "true"},
        .resources = {}, .dependencies = {}
    });
    job.add_task({
        .id = "right", .name = "Right",
        .process = {.executable = "true"},
        .resources = {}, .dependencies = {}
    });

    const auto success = runner.run(job, runtime, resources, backend);
    assert(success.succeeded);
    assert(success.executions.size() == 3);
    assert(success.executions[0].task_id == "left");
    assert(success.executions[1].task_id == "right");
    assert(success.executions[2].task_id == "finish");
    for (const auto& execution : success.executions) {
        assert(execution.state == hamon::ExecutionState::succeeded);
        assert(execution.result.has_value());
    }
    assert(resources.usage().active_reservations == 0);

    hamon::Job failure("fail-fast");
    failure.add_task({
        .id = "dependent", .name = "Must not run",
        .process = {.executable = "true"},
        .resources = {}, .dependencies = {"fails"}
    });
    failure.add_task({
        .id = "fails", .name = "Fails",
        .process = {.executable = "false"},
        .resources = {}, .dependencies = {}
    });

    const auto failed = runner.run(failure, runtime, resources, backend);
    assert(!failed.succeeded);
    assert(failed.executions.size() == 2);
    assert(failed.executions[0].task_id == "fails");
    assert(failed.executions[0].state == hamon::ExecutionState::failed);
    assert(failed.executions[1].task_id == "dependent");
    assert(failed.executions[1].state == hamon::ExecutionState::cancelled);
    assert(resources.usage().active_reservations == 0);

    hamon::Job parallel("parallel-job");
    parallel.add_task({
        .id = "one", .name = "One",
        .process = {.executable = "sleep", .arguments = {"0.4"}},
        .resources = {}, .dependencies = {}
    });
    parallel.add_task({
        .id = "two", .name = "Two",
        .process = {.executable = "sleep", .arguments = {"0.4"}},
        .resources = {}, .dependencies = {}
    });
    parallel.add_task({
        .id = "join", .name = "Join",
        .process = {.executable = "true"},
        .resources = {}, .dependencies = {"one", "two"}
    });

    const auto start = std::chrono::steady_clock::now();
    const auto concurrent = runner.run(parallel, runtime, resources, backend, 2);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    assert(concurrent.succeeded);
    assert(concurrent.executions.size() == 3);
    assert(elapsed < std::chrono::milliseconds(750));
    assert(concurrent.executions.back().task_id == "join");
    assert(resources.usage().active_reservations == 0);

    bool rejected_zero_parallelism = false;
    try {
        (void)runner.run(job, runtime, resources, backend, 0);
    } catch (const std::invalid_argument&) {
        rejected_zero_parallelism = true;
    }
    assert(rejected_zero_parallelism);
}
