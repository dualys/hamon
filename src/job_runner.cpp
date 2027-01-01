#include <hamon/job_runner.hpp>

#include <algorithm>
#include <chrono>
#include <future>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace hamon {
namespace {

Execution make_execution(const std::string& job_id, const TaskSpec& task) {
    Execution execution;
    execution.id = job_id + "/" + task.id + "/1";
    execution.job_id = job_id;
    execution.task_id = task.id;
    return execution;
}

bool dependencies_succeeded(
    const TaskSpec& task,
    const std::unordered_map<std::string, ExecutionState>& states) {
    return std::all_of(
        task.dependencies.begin(), task.dependencies.end(),
        [&](const std::string& dependency) {
            const auto it = states.find(dependency);
            return it != states.end() && it->second == ExecutionState::succeeded;
        });
}

} // namespace

JobRunResult JobRunner::run(const Job& job,
                            const Runtime& runtime,
                            ResourceManager& resources,
                            ResourceBackend& backend,
                            std::size_t max_parallelism) const {
    job.validate();
    if (max_parallelism == 0) {
        throw std::invalid_argument("max_parallelism must be greater than zero");
    }

    struct ActiveExecution {
        std::string task_id;
        std::future<Execution> future;
    };

    JobRunResult report;
    std::vector<const TaskSpec*> pending;
    pending.reserve(job.tasks().size());
    for (const auto& task : job.tasks()) {
        pending.push_back(&task);
    }

    std::unordered_map<std::string, ExecutionState> states;
    states.reserve(job.tasks().size());
    std::vector<ActiveExecution> active;
    active.reserve(max_parallelism);
    bool stopping = false;

    while (!pending.empty() || !active.empty()) {
        bool launched_any = false;

        // Start ready tasks while slots and declared resource budgets permit.
        while (!stopping && active.size() < max_parallelism) {
            auto ready = std::find_if(
                pending.begin(), pending.end(),
                [&](const TaskSpec* task) {
                    return dependencies_succeeded(*task, states);
                });

            if (ready == pending.end()) {
                break;
            }

            const TaskSpec& task = **ready;
            Execution execution = make_execution(job.id(), task);
            execution.state = ExecutionState::starting;

            try {
                resources.reserve(execution.id, task.resources);
            } catch (const std::runtime_error&) {
                // A known budget may become available when an active task ends.
                // If nothing is active, this request can never be admitted.
                if (!active.empty()) {
                    break;
                }
                execution.state = ExecutionState::failed;
                execution.error = "Resource reservation could not be admitted";
                states.emplace(task.id, execution.state);
                report.executions.push_back(std::move(execution));
                stopping = true;
                break;
            } catch (const std::exception& error) {
                execution.state = ExecutionState::failed;
                execution.error = error.what();
                states.emplace(task.id, execution.state);
                report.executions.push_back(std::move(execution));
                stopping = true;
                break;
            }

            pending.erase(ready);
            try {
                auto launched = runtime.launch(task.process, task.resources, backend);
                execution.resources = launched.resources;

                if (!launched.resources.all_requested_enforced()) {
                    (void)launched.process.terminate();
                    execution.result = launched.process.wait();
                    execution.state = ExecutionState::failed;
                    execution.error =
                        "One or more requested resource constraints were not enforced";
                    (void)resources.release(execution.id);
                    states.emplace(task.id, execution.state);
                    report.executions.push_back(std::move(execution));
                    stopping = true;
                    break;
                }

                execution.state = ExecutionState::running;
                const std::string reservation_id = execution.id;
                auto future = std::async(
                    std::launch::async,
                    [process = std::move(launched.process),
                     execution = std::move(execution),
                     &resources,
                     reservation_id]() mutable {
                        try {
                            execution.result = process.wait();
                            execution.state =
                                execution.result->exited_normally &&
                                        execution.result->exit_code == 0
                                    ? ExecutionState::succeeded
                                    : ExecutionState::failed;
                            if (execution.state == ExecutionState::failed) {
                                execution.error = "Process exited unsuccessfully";
                            }
                        } catch (const std::exception& error) {
                            execution.state = ExecutionState::failed;
                            execution.error = error.what();
                        }
                        (void)resources.release(reservation_id);
                        return execution;
                    });
                active.push_back({task.id, std::move(future)});
                launched_any = true;
            } catch (const std::exception& error) {
                (void)resources.release(execution.id);
                execution.state = ExecutionState::failed;
                execution.error = error.what();
                states.emplace(task.id, execution.state);
                report.executions.push_back(std::move(execution));
                stopping = true;
                break;
            }
        }

        // Collect every completed process. Completion order is intentionally
        // reflected in the report; dependencies use task IDs, not vector order.
        for (std::size_t i = 0; i < active.size();) {
            if (active[i].future.wait_for(std::chrono::milliseconds(0)) ==
                std::future_status::ready) {
                Execution completed = active[i].future.get();
                states[completed.task_id] = completed.state;
                if (completed.state == ExecutionState::failed) {
                    stopping = true;
                }
                report.executions.push_back(std::move(completed));
                active.erase(active.begin() + static_cast<std::ptrdiff_t>(i));
            } else {
                ++i;
            }
        }

        if (stopping) {
            for (const TaskSpec* task : pending) {
                Execution cancelled = make_execution(job.id(), *task);
                cancelled.state = ExecutionState::cancelled;
                cancelled.error = "Not started because an earlier task failed";
                states.emplace(task->id, cancelled.state);
                report.executions.push_back(std::move(cancelled));
            }
            pending.clear();
        }

        if (!active.empty() && (!launched_any || active.size() >= max_parallelism ||
                                stopping || pending.empty())) {
            // Block on one active process instead of busy-spinning. Other
            // completed futures are collected at the top of the next pass.
            active.front().future.wait();
        } else if (!active.empty() && !pending.empty() && !launched_any) {
            active.front().future.wait();
        } else if (active.empty() && !pending.empty() && !stopping) {
            // No active task can release resources and no ready task was
            // admitted: fail rather than deadlock on an impossible request.
            const TaskSpec& task = *pending.front();
            Execution failed = make_execution(job.id(), task);
            failed.state = ExecutionState::failed;
            failed.error = "No runnable task could be admitted by the resource manager";
            states.emplace(task.id, failed.state);
            report.executions.push_back(std::move(failed));
            pending.erase(pending.begin());
            stopping = true;
        }
    }

    report.succeeded = std::all_of(
        report.executions.begin(), report.executions.end(),
        [](const Execution& execution) {
            return execution.state == ExecutionState::succeeded;
        });
    return report;
}

} // namespace hamon
