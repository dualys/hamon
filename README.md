# Hamon

Hamon is a C++20 runtime foundation for declaring jobs and tasks, launching
local processes, and managing explicit resource reservations.

## v0.2 scope

Implemented: C++20/CMake library; local process creation via `posix_spawnp`;
process state/wait/SIGTERM; Job and Task declarations with dependency-cycle
validation; a bounded-concurrency dependency-aware local JobRunner;
runtime-local resource reservation accounting; resource backend reports; CPU
affinity application on Linux and FreeBSD after process creation.

Not implemented: distributed execution; kernel memory or process-count limits;
CPU affinity guaranteed before child startup; full sandboxing, namespaces,
jails or container isolation.

The JobRunner accepts a maximum parallelism value (default: 1). Ready tasks
may run concurrently up to that limit. A task starts only after all its
dependencies have succeeded. On the first failure, no new tasks are launched;
already-running tasks are allowed to finish, and tasks not yet started are
marked cancelled. Resource reservations are released when each process ends.

Reservations are Hamon bookkeeping and do not impose kernel limits.

## Build

Requirements: CMake 3.20+, a C++20 compiler and POSIX.

```sh
git clone --branch v0.2-foundation https://github.com/dualys/hamon.git
cd hamon
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Run examples:

```sh
./build/hamon_run_process
./build/hamon_run_process_with_resources
./build/hamon_run_job
```

## Resource semantics

`ResourceManager::reserve` only validates and accounts for runtime-local
reservations. `PosixResourceBackend` applies CPU affinity to an already
created process using Linux `sched_setaffinity` or FreeBSD
`cpuset_setaffinity`. There is a post-spawn startup race. Memory and
process-count requests are reported `unsupported`, never silently enforced.

The JobRunner refuses to continue a task when a requested resource constraint
is reported as unsupported or failed. It terminates that process and records
a failed Execution. This does not remove the documented post-spawn race.

Call `Process::wait()` to collect the exit status and reap the child. The
JobRunner waits for every process it launches before returning; there is no
independent background supervisor or reaper.

## Job execution

```cpp
#include <hamon/job_runner.hpp>
#include <hamon/resource_backend_posix.hpp>

hamon::Job job("example");
job.add_task({
    .id = "prepare",
    .name = "Prepare",
    .process = {.executable = "echo", .arguments = {"prepare"}},
    .resources = {},
    .dependencies = {}
});
job.add_task({
    .id = "finish",
    .name = "Finish",
    .process = {.executable = "echo", .arguments = {"finish"}},
    .resources = {},
    .dependencies = {"prepare"}
});

hamon::Runtime runtime;
hamon::ResourceManager resources;
hamon::PosixResourceBackend backend;
hamon::JobRunner runner;
auto result = runner.run(job, runtime, resources, backend, 4);
```

The last argument sets the maximum number of concurrent processes. Inspect
each `Execution` in `result.executions` for its state, process result,
resource report and error. Completion records are returned in completion
order; dependent tasks still wait for all dependencies to succeed.
`result.succeeded` is true only when all tasks completed successfully.

## Process API sketch

```cpp
#include <hamon/resource_backend_posix.hpp>
#include <hamon/runtime.hpp>

hamon::Runtime runtime;
hamon::PosixResourceBackend backend;
auto launched = runtime.launch(
    {.executable = "echo", .arguments = {"hello"}},
    {.cpu_affinity = {}, .memory_limit_bytes = {}, .process_limit = {}}, backend);
auto result = launched.process.wait();
```

Inspect `launched.resources` before assuming a constraint was applied.
