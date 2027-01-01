#pragma once

#include <chrono>
#include <memory>
#include <string>
#include <vector>

namespace hamon {

enum class ProcessState {
    running,
    exited
};

struct ProcessSpec {
    std::string executable;
    std::vector<std::string> arguments;
};

struct ProcessResult {
    int exit_code{};
    bool exited_normally{};
};

class Process {
public:
    Process() = default;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] int id() const noexcept;
    [[nodiscard]] ProcessState state() const;

    // Blocks until the child exits. Repeated calls return the cached result.
    [[nodiscard]] ProcessResult wait();

    // Sends SIGTERM. Returns false if the process has already exited.
    [[nodiscard]] bool terminate();

private:
    struct Impl;
    explicit Process(std::shared_ptr<Impl> impl);
    [[nodiscard]] static Process adopt(int process_id);
    std::shared_ptr<Impl> impl_;

    friend class Runtime;
};

} // namespace hamon
