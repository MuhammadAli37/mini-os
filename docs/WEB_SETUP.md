# MiniOS Web Setup

MiniOS Web keeps the original C++17 simulation core and exposes it through a localhost-only HTTP API. The React application never reimplements the operating-system algorithms and never invokes PowerShell or arbitrary host commands.

## Prerequisites

- Windows 10 or 11
- Visual Studio C++ Build Tools with the x64 toolchain
- CMake and Ninja bundled with Visual Studio
- Node.js 20 or newer and `npm.cmd`

No GCC installation is required. The repository has no external C++ dependency downloads; its small HTTP and JSON layers are compiled directly into `MiniOSWeb.exe` and bind only to `127.0.0.1`.

## One-command start

From PowerShell in the project root:

```powershell
.\start-minios.ps1
```

The script builds the backend if necessary, installs frontend packages if `node_modules` is missing, starts both services, checks backend health, and prints:

- Frontend: `http://localhost:5173`
- Backend: `http://127.0.0.1:8080`

The script does not alter PowerShell execution policy. If local policy prevents scripts from running, use the separate commands below or ask your administrator to enable an appropriate signed/local-script policy.

## Separate development commands

Build and test the C++ CLI, core, tests, and backend:

```powershell
.\scripts\build-web-msvc.cmd
```

Run the backend:

```powershell
.\build-web\backend\MiniOSWeb.exe
```

In a second PowerShell window, install and start the frontend:

```powershell
cd .\frontend
npm.cmd install
npm.cmd run dev
```

Create a frontend production build and run frontend tests:

```powershell
cd .\frontend
npm.cmd run build
npm.cmd test
```

## Architecture and safety

- `minios_core` remains the source of truth for processes, scheduling, memory, files, and deadlock analysis.
- `MiniOSWeb` owns one `Shell` instance. REST operations and terminal commands share that exact state.
- Requests are processed serially, so mutations cannot race.
- The server binds exclusively to IPv4 loopback and accepts request bodies up to 1 MiB.
- CORS is emitted only for `http://localhost:5173`; requests carrying another `Origin` are rejected.
- Virtual file paths are handled only by `FileSystem`. They are never forwarded to Windows filesystem APIs.
- Terminal text is passed only to `Shell::executeLine`; it cannot launch host commands.

## API summary

| Method | Path | Purpose |
| --- | --- | --- |
| GET | `/api/health` | Readiness check |
| GET | `/api/system` | Dashboard telemetry |
| GET/POST | `/api/processes` | List or create processes |
| POST | `/api/processes/{pid}/suspend` | Suspend process |
| POST | `/api/processes/{pid}/resume` | Resume process |
| POST | `/api/processes/{pid}/run` | Execute one or more time units |
| DELETE | `/api/processes/{pid}` | Terminate process and release memory |
| POST | `/api/scheduling/run` | Run FCFS, SJF, RR, or Priority |
| GET | `/api/memory` | Memory map and statistics |
| POST | `/api/memory/allocate` | Allocate by First/Best/Worst Fit |
| POST | `/api/memory/deallocate` | Release process memory |
| GET/POST/PUT/DELETE | `/api/files` | Operate on the virtual filesystem |
| GET | `/api/deadlock` | Read resource matrices |
| POST | `/api/deadlock/configure` | Set matrix dimensions |
| PUT | `/api/deadlock` | Update available/allocation/maximum values |
| POST | `/api/deadlock/check` | Run Banker's Algorithm |
| POST | `/api/deadlock/demo` | Load a safe or unsafe example |
| POST | `/api/terminal/execute` | Execute an allowlisted MiniOS shell command |

All mutation bodies use JSON. Validation errors return HTTP 400, missing objects return 404, and invalid state transitions return 409.
