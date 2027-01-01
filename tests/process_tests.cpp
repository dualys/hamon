#include <hamon/job.hpp>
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

    const auto process = runtime.launch({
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
}
