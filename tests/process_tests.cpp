#include <hamon/job.hpp>
#include <hamon/resource_manager.hpp>
#include <hamon/resource_backend_posix.hpp>
#include <hamon/runtime.hpp>

#include <cassert>
#include <stdexcept>

int main() {
    hamon::Runtime runtime;

    bool rejected_empty_command = false;
    try {
        (void)runtime.launch({});
    } catch (const std::invalid_argument&) {
        rejected_empty_command = true;
    }
    assert(rejected_empty_command);

    auto process = runtime.launch({
        .executable = "true",
        .arguments = {}
    });
    assert(process.valid());
    const auto result = process.wait();
    assert(result.exited_normally);
    assert(result.exit_code == 0);
    assert(process.state() == hamon::ProcessState::exited);

    hamon::Job job("job-001");
    job.add_task({
        .id = "prepare",
        .name = "Prepare input",
        .process = {.executable = "true"},
        .resources = {},
        .dependencies = {}
    });
    job.add_task({
        .id = "compute",
        .name = "Compute",
        .process = {.executable = "true"},
        .resources = {},
        .dependencies = {"prepare"}
    });
    job.validate();
    assert(job.tasks().size() == 2);

    bool rejected_cycle = false;
    hamon::Job cyclic("job-cycle");
    cyclic.add_task({
        .id = "a", .name = "A", .process = {.executable = "true"},
        .resources = {}, .dependencies = {"b"}
    });
    cyclic.add_task({
        .id = "b", .name = "B", .process = {.executable = "true"},
        .resources = {}, .dependencies = {"a"}
    });
    try {
        cyclic.validate();
    } catch (const std::invalid_argument&) {
        rejected_cycle = true;
    }
    assert(rejected_cycle);

    hamon::ResourceManager resources({
        .cpu_ids = {0, 1, 2, 3},
        .memory_budget_bytes = 1024,
        .process_budget = 4
    });
    resources.reserve("task-a", {
        .cpu_affinity = {0, 1},
        .memory_limit_bytes = 512,
        .process_limit = 2
    });
    assert(resources.usage().reserved_memory_bytes == 512);
    assert(resources.usage().reserved_processes == 2);

    bool rejected_overcommit = false;
    try {
        resources.reserve("task-b", {.memory_limit_bytes = 600});
    } catch (const std::runtime_error&) {
        rejected_overcommit = true;
    }
    assert(rejected_overcommit);
    assert(resources.release("task-a"));
    assert(!resources.release("task-a"));
    assert(resources.usage().active_reservations == 0);

    hamon::PosixResourceBackend backend;
    auto limited = runtime.launch(
        {.executable = "true", .arguments = {}},
        {.cpu_affinity = {}, .memory_limit_bytes = 4096, .process_limit = {}},
        backend);
    assert(limited.resources.memory_limit.status == hamon::ResourceApplyStatus::unsupported);
    assert(!limited.resources.all_requested_enforced());
    const auto limited_result = limited.process.wait();
    assert(limited_result.exited_normally && limited_result.exit_code == 0);
}
