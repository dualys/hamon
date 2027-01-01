#pragma once
#include <hamon/resource_backend.hpp>
namespace hamon {
// CPU affinity on Linux/FreeBSD. Memory/process-count limits report unsupported.
class PosixResourceBackend final : public ResourceBackend {
public:
    [[nodiscard]] ResourceApplyReport apply(int process_id,
        const ResourceSet& request) override;
};
} // namespace hamon
