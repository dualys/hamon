#include <hamon/resource_backend_posix.hpp>
#include <cerrno>
#include <cstring>
#include <string>
#include <utility>
#if defined(__linux__)
#include <sched.h>
#include <sys/types.h>
#elif defined(__FreeBSD__)
#include <sys/param.h>
#include <sys/cpuset.h>
#include <sys/types.h>
#endif
namespace hamon {
namespace {
ResourceConstraintResult make_result(ResourceApplyStatus status, std::string message = {}) {
    return {status, std::move(message)};
}
}
ResourceApplyReport PosixResourceBackend::apply(int process_id, const ResourceSet& request) {
    request.validate();
    ResourceApplyReport report;
    if (process_id <= 0) {
        const auto invalid = make_result(ResourceApplyStatus::failed, "Invalid process ID");
        report.cpu_affinity = request.cpu_affinity.empty() ? make_result(ResourceApplyStatus::not_requested) : invalid;
        report.memory_limit = request.memory_limit_bytes ? invalid : make_result(ResourceApplyStatus::not_requested);
        report.process_limit = request.process_limit ? invalid : make_result(ResourceApplyStatus::not_requested);
        return report;
    }
    if (request.cpu_affinity.empty()) {
        report.cpu_affinity = make_result(ResourceApplyStatus::not_requested);
    } else {
#if defined(__linux__)
        cpu_set_t set;
        CPU_ZERO(&set);
        bool invalid_cpu = false;
        for (const unsigned cpu : request.cpu_affinity) {
            if (cpu >= CPU_SETSIZE) { invalid_cpu = true; break; }
            CPU_SET(cpu, &set);
        }
        if (invalid_cpu) report.cpu_affinity = make_result(ResourceApplyStatus::failed, "CPU ID exceeds CPU_SETSIZE");
        else if (::sched_setaffinity(static_cast<pid_t>(process_id), sizeof(set), &set) == 0)
            report.cpu_affinity = make_result(ResourceApplyStatus::enforced);
        else report.cpu_affinity = make_result(ResourceApplyStatus::failed, std::strerror(errno));
#elif defined(__FreeBSD__)
        cpuset_t set;
        CPU_ZERO(&set);
        bool invalid_cpu = false;
        for (const unsigned cpu : request.cpu_affinity) {
            if (cpu >= CPU_SETSIZE) { invalid_cpu = true; break; }
            CPU_SET(cpu, &set);
        }
        if (invalid_cpu) report.cpu_affinity = make_result(ResourceApplyStatus::failed, "CPU ID exceeds CPU_SETSIZE");
        else if (::cpuset_setaffinity(CPU_LEVEL_WHICH, CPU_WHICH_PID,
                                      static_cast<id_t>(process_id), sizeof(set), &set) == 0)
            report.cpu_affinity = make_result(ResourceApplyStatus::enforced);
        else report.cpu_affinity = make_result(ResourceApplyStatus::failed, std::strerror(errno));
#else
        report.cpu_affinity = make_result(ResourceApplyStatus::unsupported,
                                           "CPU affinity is not implemented for this operating system");
#endif
    }
    report.memory_limit = request.memory_limit_bytes
        ? make_result(ResourceApplyStatus::unsupported, "Per-process memory limit is not implemented")
        : make_result(ResourceApplyStatus::not_requested);
    report.process_limit = request.process_limit
        ? make_result(ResourceApplyStatus::unsupported, "Per-process process-count limit is not implemented")
        : make_result(ResourceApplyStatus::not_requested);
    return report;
}
} // namespace hamon
