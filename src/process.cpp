#include <hamon/process.hpp>

#include <cerrno>
#include <csignal>
#include <mutex>
#include <stdexcept>
#include <system_error>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace hamon {

struct Process::Impl {
    explicit Impl(pid_t child) : pid(child) {}

    pid_t pid{-1};
    mutable std::mutex mutex;
    bool reaped{false};
    int status{0};
};

Process::Process(std::shared_ptr<Impl> impl) : impl_(std::move(impl)) {}

Process Process::adopt(int process_id) {
    return Process(std::make_shared<Impl>(static_cast<pid_t>(process_id)));
}

bool Process::valid() const noexcept {
    return static_cast<bool>(impl_);
}

int Process::id() const noexcept {
    return impl_ ? static_cast<int>(impl_->pid) : -1;
}

ProcessState Process::state() const {
    if (!impl_) {
        throw std::logic_error("state() called on an empty Process");
    }

    std::lock_guard lock(impl_->mutex);
    if (impl_->reaped) {
        return ProcessState::exited;
    }

    int status = 0;
    const pid_t result = ::waitpid(impl_->pid, &status, WNOHANG);
    if (result == impl_->pid) {
        impl_->status = status;
        impl_->reaped = true;
        return ProcessState::exited;
    }
    if (result == -1 && errno != EINTR) {
        throw std::system_error(errno, std::generic_category(), "waitpid");
    }
    return ProcessState::running;
}

ProcessResult Process::wait() {
    if (!impl_) {
        throw std::logic_error("wait() called on an empty Process");
    }

    std::lock_guard lock(impl_->mutex);
    while (!impl_->reaped) {
        const pid_t result = ::waitpid(impl_->pid, &impl_->status, 0);
        if (result == impl_->pid) {
            impl_->reaped = true;
        } else if (result == -1 && errno != EINTR) {
            throw std::system_error(errno, std::generic_category(), "waitpid");
        }
    }

    if (WIFEXITED(impl_->status)) {
        return {WEXITSTATUS(impl_->status), true};
    }
    if (WIFSIGNALED(impl_->status)) {
        return {128 + WTERMSIG(impl_->status), false};
    }
    return {-1, false};
}

bool Process::terminate() {
    if (!impl_) {
        throw std::logic_error("terminate() called on an empty Process");
    }

    std::lock_guard lock(impl_->mutex);
    if (impl_->reaped) {
        return false;
    }

    if (::kill(impl_->pid, SIGTERM) == 0) {
        return true;
    }
    if (errno == ESRCH) {
        return false;
    }
    throw std::system_error(errno, std::generic_category(), "kill(SIGTERM)");
}

} // namespace hamon
