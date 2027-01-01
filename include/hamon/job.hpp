#pragma once

#include <hamon/task.hpp>

#include <string>
#include <vector>

namespace hamon {

class Job {
public:
    explicit Job(std::string id);

    [[nodiscard]] const std::string& id() const noexcept;
    [[nodiscard]] const std::vector<TaskSpec>& tasks() const noexcept;

    // Task identifiers must be unique within a Job.
    void add_task(TaskSpec task);

    // Validates process declarations, resources, dependencies and cycles.
    void validate() const;

private:
    std::string id_;
    std::vector<TaskSpec> tasks_;
};

} // namespace hamon
