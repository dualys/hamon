#pragma once
#include <hamon/process.hpp>
#include <hamon/resource_backend.hpp>
namespace hamon {
struct ResourceLaunchResult { Process process; ResourceApplyReport resources; };
// Resource application in v0.2 occurs after spawn; startup races are possible.
class Runtime {
public:
    [[nodiscard]] Process launch(const ProcessSpec& spec) const;
    [[nodiscard]] ResourceLaunchResult launch(const ProcessSpec& spec,
        const ResourceSet& resources, ResourceBackend& backend) const;
};
} // namespace hamon
