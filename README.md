# MiniOS

> MiniOS now includes a full-stack web interface while preserving the original C++17 command-line application and simulation core.

## Web application

The web dashboard provides live Process Management, CPU Scheduling, Memory Management, Virtual File System, Deadlock Management, and MiniOS Terminal modules. Every operation is executed by the C++ backend; the React client contains presentation and API integration code only.

Start both services from PowerShell:

```powershell
.\start-minios.ps1
```

Then open `http://localhost:5173`. The backend listens only at `http://127.0.0.1:8080`.

For prerequisites, individual development commands, the API table, and security notes, see [docs/WEB_SETUP.md](docs/WEB_SETUP.md).

MiniOS is a dependency-free, user-space operating-system simulator written in C++17. It provides an interactive terminal for exploring process life cycles, CPU scheduling, contiguous memory allocation, a virtual file system, and deadlock avoidance with Banker's Algorithm. It is intended for university demonstrations and experiments; it is not a bootable kernel.

## Objectives

- Demonstrate how a Process Control Block tracks process identity, timing, priority, memory, and state.
- Compare FCFS, non-preemptive SJF, Round Robin, and non-preemptive priority scheduling.
- Visualize contiguous RAM blocks and First Fit, Best Fit, and Worst Fit placement.
- Provide realistic in-memory file and directory operations with absolute and relative paths.
- Show how Banker's Algorithm accepts only resource requests that preserve a safe state.
- Keep the design modular, portable, testable, and suitable for a viva or live classroom demo.

## Features

### Process management

Processes receive monotonically increasing PIDs and have New, Ready, Running, Waiting, and Terminated states. The shell can create, list, suspend, resume, and terminate processes. Suspending a process puts it in Waiting; resuming returns it to Ready. Termination automatically releases its simulated RAM.

`run <pid> [time-units]` dispatches a process, deducts time from its remaining burst, and returns it to Ready or moves it to Terminated when execution completes. This makes execution and state transitions observable independently of comparative scheduling reports.

### CPU scheduling

The scheduler respects arrival times and calculates completion, turnaround, and waiting time for every process. It reports averages and a text Gantt chart. Lower numeric values represent higher priority. SJF and priority scheduling are non-preemptive; Round Robin accepts a positive time quantum. Scheduling is a comparison simulation and does not destroy the process list, so the same workload can be evaluated with every algorithm.

### Memory management

MiniOS starts with 1,024 simulated bytes of contiguous RAM. An active process may own one block. First Fit, Best Fit, and Worst Fit are supported. Deallocation coalesces adjacent holes. The `memory` report distinguishes allocated/free blocks and reports external fragmentation as total free space minus the largest free block.

### Virtual file system

The file system exists in memory for the lifetime of the program. It supports files, directories, relative/absolute paths, `.` and `..`, reads, replacement writes, append writes, rename, and safe removal. Non-empty directories and the current/root directory cannot be deleted.

### Deadlock management

The deadlock module stores Available, Allocation, Maximum, and calculated Need matrices. It runs the safety algorithm, displays a safe sequence when one exists, grants safe requests atomically, rejects unsafe requests, and supports releases. A standard five-process safe example is loaded at startup; safe and unsafe demonstrations are built in.

## Architecture

```text
MiniOS/
|-- main.cpp                     Program entry point
|-- CMakeLists.txt               Build and test configuration
|-- README.md
|-- include/
|   |-- ProcessManager.h         PCB and process state operations
|   |-- CPUScheduler.h           Scheduling inputs and results
|   |-- MemoryManager.h          Contiguous memory model
|   |-- FileSystem.h             In-memory tree file system
|   |-- DeadlockManager.h        Banker's Algorithm model
|   `-- Shell.h                  Command dispatcher
|-- src/                         Module implementations
`-- tests/tests.cpp              Dependency-free automated tests
```

`minios_core` is a reusable static library. Both the interactive `MiniOS` executable and the `MiniOSTests` executable link to it. The shell owns each manager and coordinates cross-module rules such as releasing memory when a process is killed.

## Requirements

- Windows 10 or 11
- A C++17 compiler: Visual Studio 2019/2022 Build Tools, MinGW-w64 GCC, or LLVM/Clang
- CMake 3.16 or newer
- VS Code with the Microsoft C/C++ and CMake Tools extensions (recommended)

## Build and run

From a Developer PowerShell or a terminal where CMake and the compiler are on `PATH`:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

With a single-configuration generator (such as MinGW Makefiles or Ninja), run:

```powershell
.\build\MiniOS.exe
```

With Visual Studio's multi-configuration generator, run:

```powershell
.\build\Release\MiniOS.exe
```

If Visual Studio Build Tools are installed but `cmake` and `cl` are not on
`PATH`, the included helper discovers them, builds a Debug configuration, and
runs the tests:

```powershell
.\scripts\build-and-test-msvc.cmd
.\build\MiniOS.exe
```

## Run tests

```powershell
ctest --test-dir build -C Release --output-on-failure
```

You may also run `MiniOSTests.exe` directly from `build` or `build\Release`. The test suite covers process transitions, all scheduler timing behavior, idle CPU intervals, invalid quantum handling, allocation/deallocation and fragmentation, file operations, safe and unsafe Banker states, resource requests, shell integration, quoted text, and invalid input.

## Sample session

```text
MiniOS:/> createprocess compiler 7 2 0
MiniOS:/> createprocess editor 4 1 1
MiniOS:/> createprocess backup 3 3 2
MiniOS:/> ps
MiniOS:/> run 1 2
MiniOS:/> schedule fcfs
MiniOS:/> schedule sjf
MiniOS:/> schedule rr 2
MiniOS:/> schedule priority
MiniOS:/> allocate 1 256 first
MiniOS:/> allocate 2 128 best
MiniOS:/> memory
MiniOS:/> mkdir coursework
MiniOS:/> cd coursework
MiniOS:/coursework> touch notes.txt
MiniOS:/coursework> write notes.txt "CPU scheduling notes"
MiniOS:/coursework> write -a notes.txt " - Round Robin is preemptive"
MiniOS:/coursework> cat notes.txt
MiniOS:/coursework> deadlock check
MiniOS:/coursework> deadlock demo unsafe
MiniOS:/coursework> deadlock demo safe
```

Type `help` inside MiniOS for complete syntax. File names and text containing spaces can be quoted.

## OS concepts demonstrated

- **PCB and process states:** a PCB is the operating system's record of a process. MiniOS stores scheduling attributes, state, remaining time, and simulated memory ownership.
- **Scheduling:** waiting time is `turnaround - burst`; turnaround is `completion - arrival`. Arrival-aware ready queues prevent a process from running before it exists.
- **Contiguous allocation:** each request occupies one continuous region. Placement strategy affects hole selection and external fragmentation.
- **Hierarchical file systems:** directories form a tree, paths locate nodes, and the current directory provides context for relative paths.
- **Deadlock avoidance:** Banker's Algorithm compares each process's remaining Need with currently Available resources and simulates completion before declaring a state safe.

## Limitations

- This is a deterministic single-threaded simulator, not a real kernel; it does not execute native processes or perform actual context switches.
- Scheduling calculations do not mutate or terminate PCBs, allowing one workload to be compared across algorithms.
- Memory sizes are abstract bytes, and each process owns at most one contiguous block.
- The virtual file system is intentionally in-memory and is not persisted when MiniOS exits.
- Priority aging, paging, segmentation, file permissions, journaling, devices, networking, and authentication are outside the project scope.

## Academic demo suggestions

Create three processes with different arrival, burst, and priority values, then run all four schedulers and explain the Gantt charts. Allocate and free differently sized blocks to show fragmentation and placement strategies. Finally, compare `deadlock demo safe` with `deadlock demo unsafe`, and explain how Available, Allocation, Maximum, and Need determine whether every process can finish.

#   m i n i - o s  
 