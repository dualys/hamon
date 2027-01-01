cmake_minimum_required(VERSION 3.20)
project(Hamon VERSION 0.2.0 LANGUAGES CXX)

include(CTest)
find_package(Threads REQUIRED)
option(HAMON_BUILD_EXAMPLES "Build Hamon examples" ON)
option(HAMON_BUILD_TESTS "Build Hamon tests" ON)

if(NOT UNIX)
    message(FATAL_ERROR "Hamon v0.2 currently requires a POSIX platform.")
endif()

add_library(hamon
    src/process.cpp
    src/runtime.cpp
    src/job.cpp
    src/job_runner.cpp
    src/resource_manager.cpp
    src/resource_backend_posix.cpp
)
add_library(Hamon::hamon ALIAS hamon)

target_compile_features(hamon PUBLIC cxx_std_20)
target_include_directories(hamon
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_options(hamon PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(hamon PUBLIC Threads::Threads)

if(HAMON_BUILD_EXAMPLES)
    add_executable(hamon_run_process examples/run_process.cpp)
    target_link_libraries(hamon_run_process PRIVATE Hamon::hamon)
    add_executable(hamon_run_process_with_resources examples/run_process_with_resources.cpp)
    target_link_libraries(hamon_run_process_with_resources PRIVATE Hamon::hamon)
    add_executable(hamon_run_job examples/run_job.cpp)
    target_link_libraries(hamon_run_job PRIVATE Hamon::hamon)
endif()

if(BUILD_TESTING AND HAMON_BUILD_TESTS)
    add_executable(hamon_process_tests tests/process_tests.cpp)
    target_link_libraries(hamon_process_tests PRIVATE Hamon::hamon)
    add_test(NAME hamon_process_tests COMMAND hamon_process_tests)

    add_executable(hamon_job_runner_tests tests/job_runner_tests.cpp)
    target_link_libraries(hamon_job_runner_tests PRIVATE Hamon::hamon)
    add_test(NAME hamon_job_runner_tests COMMAND hamon_job_runner_tests)

    if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
        add_executable(hamon_freebsd_affinity_test tests/freebsd_affinity_test.cpp)
        target_link_libraries(hamon_freebsd_affinity_test PRIVATE Hamon::hamon)
        add_test(NAME hamon_freebsd_affinity_test COMMAND hamon_freebsd_affinity_test)
    endif()
endif()
