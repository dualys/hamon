#pragma once

#include <hamon/process.hpp>

namespace hamon {

// v0.2 first vertical slice: local POSIX process creation and supervision.
class Runtime {
public:
    [[nodiscard]] Process launch(const ProcessSpec& spec) const;
};

} // namespace hamon
