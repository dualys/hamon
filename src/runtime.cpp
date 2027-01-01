#include <hamon/runtime.hpp>
#include <spawn.h>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>
extern char** environ;
namespace hamon {
Process Runtime::launch(const ProcessSpec& spec) const {
    if (spec.executable.empty()) throw std::invalid_argument("ProcessSpec.executable must not be empty");
    std::vector<std::string> storage;
    storage.reserve(spec.arguments.size() + 1);
    storage.push_back(spec.executable);
    storage.insert(storage.end(), spec.arguments.begin(), spec.arguments.end());
    std::vector<char*> argv;
    argv.reserve(storage.size() + 1);
    for (auto& item : storage) argv.push_back(item.data());
    argv.push_back(nullptr);
    pid_t child = -1;
    const int error = ::posix_spawnp(&child, spec.executable.c_str(), nullptr, nullptr, argv.data(), environ);
    if (error != 0) throw std::system_error(error, std::generic_category(), "posix_spawnp");
    return Process(std::make_shared<Process::Impl>(child));
}
ResourceLaunchResult Runtime::launch(const ProcessSpec& spec, const ResourceSet& resources,
                                     ResourceBackend& backend) const {
    resources.validate();
    Process process = launch(spec);
    auto report = backend.apply(process.id(), resources);
    return {std::move(process), std::move(report)};
}
} // namespace hamon
