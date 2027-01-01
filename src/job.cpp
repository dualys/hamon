#include <hamon/job.hpp>

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace hamon {

void ResourceSet::validate() const {
    std::unordered_set<unsigned> seen;
    for (const auto cpu : cpu_affinity) {
        if (!seen.insert(cpu).second) {
            throw std::invalid_argument("CPU affinity contains duplicate CPU IDs");
        }
    }
    if (memory_limit_bytes && *memory_limit_bytes == 0) {
        throw std::invalid_argument("memory limit must be greater than zero");
    }
    if (process_limit && *process_limit == 0) {
        throw std::invalid_argument("process limit must be greater than zero");
    }
}

Job::Job(std::string id) : id_(std::move(id)) {
    if (id_.empty()) {
        throw std::invalid_argument("Job ID must not be empty");
    }
}

const std::string& Job::id() const noexcept { return id_; }
const std::vector<TaskSpec>& Job::tasks() const noexcept { return tasks_; }

void Job::add_task(TaskSpec task) {
    if (task.id.empty()) {
        throw std::invalid_argument("Task ID must not be empty");
    }
    if (task.name.empty()) {
        throw std::invalid_argument("Task name must not be empty");
    }
    if (task.process.executable.empty()) {
        throw std::invalid_argument("Task executable must not be empty");
    }
    if (std::any_of(tasks_.begin(), tasks_.end(),
                    [&](const TaskSpec& current) { return current.id == task.id; })) {
        throw std::invalid_argument("Duplicate Task ID: " + task.id);
    }
    task.resources.validate();
    tasks_.push_back(std::move(task));
}

void Job::validate() const {
    std::unordered_map<std::string, const TaskSpec*> by_id;
    for (const auto& task : tasks_) {
        by_id.emplace(task.id, &task);
        task.resources.validate();
    }

    for (const auto& task : tasks_) {
        std::unordered_set<std::string> unique_dependencies;
        for (const auto& dependency : task.dependencies) {
            if (dependency == task.id) {
                throw std::invalid_argument("Task cannot depend on itself: " + task.id);
            }
            if (!by_id.contains(dependency)) {
                throw std::invalid_argument("Unknown dependency '" + dependency +
                                            "' in task '" + task.id + "'");
            }
            if (!unique_dependencies.insert(dependency).second) {
                throw std::invalid_argument("Duplicate dependency '" + dependency +
                                            "' in task '" + task.id + "'");
            }
        }
    }

    enum class Mark { visiting, visited };
    std::unordered_map<std::string, Mark> marks;
    std::function<void(const std::string&)> visit = [&](const std::string& id) {
        const auto mark = marks.find(id);
        if (mark != marks.end()) {
            if (mark->second == Mark::visiting) {
                throw std::invalid_argument("Task dependency cycle detected at: " + id);
            }
            return;
        }
        marks.emplace(id, Mark::visiting);
        for (const auto& dependency : by_id.at(id)->dependencies) {
            visit(dependency);
        }
        marks[id] = Mark::visited;
    };

    for (const auto& task : tasks_) {
        visit(task.id);
    }
}

} // namespace hamon
