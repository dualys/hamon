#include <hamon/runtime.hpp>

#include <iostream>

int main() {
    hamon::Runtime runtime;
    const hamon::Process process = runtime.launch({
        .executable = "echo",
        .arguments = {"Hello from Hamon"}
    });

    const auto result = process.wait();
    std::cout << "PID: " << process.id()
              << ", exit code: " << result.exit_code << '\n';
    return result.exited_normally ? result.exit_code : 1;
}
