#include <hamon/job_runner.hpp>
#include <hamon/resource_backend_posix.hpp>

#include <cassert>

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
}
