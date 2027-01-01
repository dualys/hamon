#pragma once

#include <hamon/process.hpp>
#include <hamon/resource.hpp>

#include <string>
#include <vector>

namespace hamon {

struct TaskSpec {
    std::string id;
    std::string name;
    ProcessSpec process;
    ResourceSet resources;
    std::vector<std::string> dependencies;
};

} // namespace hamon
