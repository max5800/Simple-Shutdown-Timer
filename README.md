# Simple Shutdown Timer

A small Windows timer in honor of Shane Croft's [original Simple Shutdown Timer by PcWinTech](https://www.pcwintech.com/simple-shutdown-timer).

Set hours, minutes and seconds. Choose an action. Press **Start**. Minimize the window and get on with your work. If you change your mind, bring it back and press **Stop**.

That's the whole interaction we want to preserve. The target is a single portable Windows executable with native controls, no installer required and no background service.

**Status: prototype, not a release.** Desktop validation is incomplete and the runtime comparison with the original is blocked. This is an independent reimplementation, not an official update or a distribution of the original program.

[Preserving 48 KiB of simplicity](docs/preservation.md) — how a double-click could undo Stop, and how we tested the fix. See the [validation notes](docs/validation.md) for measured results and remaining gaps.

## Build and test

Use Visual Studio 2022 with **Desktop development with C++**, the Windows SDK and CMake 3.21 or newer. From a developer shell in the project root:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The application is `build/Release/SimpleShutdownTimer.exe`. Only this executable is intended for distribution. CTest runs separate binaries: the dialog test records requests instead of calling Windows power APIs. The portable core and simulated OS tests also build on Linux with `cmake -S . -B build && cmake --build build && ctest --test-dir build`.

## Using the prototype

Choose **Logoff**, **Reboot**, **Shutdown** (default), **Hibernate** or **Sleep**. Use up to 99 hours, 59 minutes and 59 seconds. Minimize to the taskbar; restore and press **Stop** to cancel. Closing the window cancels a pending countdown. Time asleep does not count towards the duration.

**The application issues real system requests. Save your work first.** Windows may deny or delay a request. Stop cannot withdraw a request already sent to Windows. For an immediate action, the exact argument `/sleepnow` requests sleep without a countdown. A single `HH:MM:SS` argument starts a shutdown countdown automatically. Do not use the application itself for automated tests on a working desktop.

## Project guide

- [Vision](docs/vision.md) — what belongs in the window and what stays out.
- [Behavior specification](docs/specification.md) — evidence, requirements and questions for the original.
- [Architecture](docs/architecture.md) — why C++20 and Win32, and how cancellation works.
- [Test plan](docs/testing.md) — from simulated time to real Windows power transitions.
- [Roadmap](docs/roadmap.md) — what must be true before each milestone is complete.

Read [AGENTS.md](AGENTS.md) before contributing with a coding agent. MIT is proposed for this project; no license has been adopted yet.
