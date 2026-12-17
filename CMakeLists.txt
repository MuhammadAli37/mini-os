cmake_minimum_required(VERSION 3.16)
project(MiniOS VERSION 1.0.0 LANGUAGES CXX)

option(MINIOS_BUILD_WEB_BACKEND "Build the localhost MiniOS HTTP API" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(minios_core
    src/ProcessManager.cpp
    src/CPUScheduler.cpp
    src/MemoryManager.cpp
    src/FileSystem.cpp
    src/DeadlockManager.cpp
    src/Shell.cpp
)
target_include_directories(minios_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(minios_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(minios_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(MiniOS main.cpp)
target_link_libraries(MiniOS PRIVATE minios_core)

enable_testing()
add_executable(MiniOSTests tests/tests.cpp)
target_link_libraries(MiniOSTests PRIVATE minios_core)
add_test(NAME MiniOSTests COMMAND MiniOSTests)

if(MINIOS_BUILD_WEB_BACKEND)
    add_subdirectory(backend)
endif()

