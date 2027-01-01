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
}
