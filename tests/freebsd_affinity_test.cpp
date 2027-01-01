#include <hamon/resource_backend_posix.hpp>
#include <hamon/runtime.hpp>

#include <sys/param.h>
#include <sys/cpuset.h>
#include <sys/types.h>

#include <cerrno>
#include <cstring>
#include <iostream>

namespace {

int fail(hamon::Process& process, int code, const char* message) {
    std::cerr << message;
    if (errno != 0) {
        std::cerr << ": " << std::strerror(errno);
    }
    std::cerr << '\n';
    (void)process.terminate();
    (void)process.wait();
    return code;
}

} // namespace

int main() {
    hamon::Runtime runtime;
    hamon::PosixResourceBackend backend;

    auto launched = runtime.launch(
        {
            .executable = "/bin/sleep",
            .arguments = {"2"}
        },
        {
            .cpu_affinity = {0},
            .memory_limit_bytes = {},
            .process_limit = {}
        },
        backend
    );

    if (launched.resources.cpu_affinity.status !=
        hamon::ResourceApplyStatus::enforced) {
        std::cerr << "CPU affinity was not enforced: "
                  << launched.resources.cpu_affinity.message << '\n';
        (void)launched.process.terminate();
        (void)launched.process.wait();
        return 1;
    }

    cpuset_t actual;
    CPU_ZERO(&actual);

    if (::cpuset_getaffinity(
            CPU_LEVEL_WHICH,
            CPU_WHICH_PID,
            static_cast<id_t>(launched.process.id()),
            sizeof(actual),
            &actual) != 0) {
        return fail(launched.process, 2, "cpuset_getaffinity failed");
    }

    bool only_cpu_zero = CPU_ISSET(0, &actual);
    for (int cpu = 1; cpu < CPU_SETSIZE; ++cpu) {
        if (CPU_ISSET(cpu, &actual)) {
            only_cpu_zero = false;
            break;
        }
    }

    std::cout << "PID: " << launched.process.id() << '\n';
    std::cout << "CPU 0 allowed: "
              << (CPU_ISSET(0, &actual) ? "yes" : "no") << '\n';
    std::cout << "Other CPUs allowed: "
              << (only_cpu_zero ? "no" : "yes") << '\n';
    std::cout << "Affinity verification: "
              << (only_cpu_zero ? "PASS" : "FAIL") << '\n';

    if (!only_cpu_zero) {
        (void)launched.process.terminate();
    }
    (void)launched.process.wait();

    return only_cpu_zero ? 0 : 3;
}
