#include <hamon/job_runner.hpp>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace hamon {

JobRunResult JobRunner::run(const Job& job,
                            const Runtime& runtime,
                            ResourceManager& resources,
                            ResourceBackend& backend) const {
    job.validate();

    JobRunResult report;
    std::vector<const TaskSpec*> pending;
    pending.reserve(job.tasks().size());
    for (const auto& task : job.tasks()) {
        pending.push_back(&task);
    }

    std::unordered_map<std::string, ExecutionState> states;
    states.reserve(job.tasks().size());

    while (!pending.empty()) {
        const auto ready = std::find_if(
            pending.begin(), pending.end(),
            [&](const TaskSpec* task) {
                return std::all_of(
                    task->dependencies.begin(), task->dependencies.end(),
                    [&](const std::string& dependency) {
                        const auto it = states.find(dependency);
                        return it != states.end() &&
                               it->second == ExecutionState::succeeded;
                    });
            });

        if (ready == pending.end()) {
            throw std::logic_error("JobRunner could not find a ready task in a validated job");
        }

        const TaskSpec& task = **ready;
        pending.erase(ready);

        Execution execution;
        execution.id = job.id() + "/" + task.id + "/1";
        execution.job_id = job.id();
        execution.task_id = task.id;
        execution.state = ExecutionState::starting;

        bool reserved = false;
        try {
            resources.reserve(execution.id, task.resources);
            reserved = true;

            auto launched = runtime.launch(task.process, task.resources, backend);
            execution.resources = launched.resources;

            if (!launched.resources.all_requested_enforced()) {
                (void)launched.process.terminate();
                execution.result = launched.process.wait();
                execution.state = ExecutionState::failed;
                execution.error =
                    "One or more requested resource constraints were not enforced";
            } else {
                execution.state = ExecutionState::running;
                execution.result = launched.process.wait();
                execution.state =
                    execution.result->exited_normally && execution.result->exit_code == 0
                        ? ExecutionState::succeeded
                        : ExecutionState::failed;
                if (execution.state == ExecutionState::failed) {
                    execution.error = "Process exited unsuccessfully";
                }
            }
        } catch (const std::exception& error) {
            execution.state = ExecutionState::failed;
            execution.error = error.what();
        }

        if (reserved) {
            (void)resources.release(execution.id);
        }

        states.emplace(task.id, execution.state);
        report.executions.push_back(std::move(execution));

        if (states.at(task.id) == ExecutionState::failed) {
            for (const TaskSpec* not_started : pending) {
                Execution cancelled;
                cancelled.id = job.id() + "/" + not_started->id + "/1";
                cancelled.job_id = job.id();
                cancelled.task_id = not_started->id;
                cancelled.state = ExecutionState::cancelled;
                cancelled.error = "Not started because an earlier task failed";
                states.emplace(not_started->id, ExecutionState::cancelled);
                report.executions.push_back(std::move(cancelled));
            }
            pending.clear();
            report.succeeded = false;
            return report;
        }
    }

    report.succeeded = true;
    return report;
}

} // namespace hamon
