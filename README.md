# Hamon

Hamon is a C++20 runtime foundation for declaring jobs and tasks, launching
local processes, and managing explicit resource reservations.

## v0.2 scope

Implemented: C++20/CMake library; local process creation via `posix_spawnp`;
process state/wait/SIGTERM; Job and Task declarations with dependency-cycle
validation; runtime-local resource reservation accounting; resource backend
reports; CPU affinity application on Linux and FreeBSD after process creation.

Not implemented: distributed execution; automatic Job scheduling; kernel
memory or process-count limits; CPU affinity guaranteed before child startup;
full sandboxing, namespaces, jails or container isolation.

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

Run examples: `./build/hamon_run_process` and
`./build/hamon_run_process_with_resources`.

## Resource semantics

`ResourceManager::reserve` only validates and accounts for runtime-local
reservations. `PosixResourceBackend` applies CPU affinity to an already
created process using Linux `sched_setaffinity` or FreeBSD
`cpuset_setaffinity`. There is a post-spawn startup race. Memory and
process-count requests are reported `unsupported`, never silently enforced.

Call `Process::wait()` to collect the exit status and reap the child. There is
no asynchronous supervisor or background reaper in this version. Keep the
Process handle and wait for it.

## API sketch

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
