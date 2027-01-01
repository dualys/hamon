#include <hamon/resource_backend_posix.hpp>
#include <hamon/runtime.hpp>
#include <iostream>
int main() {
    hamon::Runtime runtime;
    hamon::PosixResourceBackend backend;
    auto launched = runtime.launch(
        {.executable = "echo", .arguments = {"Hello from Hamon"}},
        {.cpu_affinity = {}, .memory_limit_bytes = {}, .process_limit = {}}, backend);
    std::cout << "PID: " << launched.process.id() << '\n';
    std::cout << "All requested constraints enforced: "
              << (launched.resources.all_requested_enforced() ? "yes" : "no") << '\n';
    const auto result = launched.process.wait();
    return result.exited_normally ? result.exit_code : 1;
}
