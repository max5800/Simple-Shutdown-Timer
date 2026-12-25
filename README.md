# Simple Shutdown Timer

A small Windows timer in honor of Shane Croft's [original Simple Shutdown Timer by PcWinTech](https://www.pcwintech.com/simple-shutdown-timer).

Set hours, minutes and seconds. Choose an action. Press **Start**. Minimize the window and get on with your work. If you change your mind, bring it back and press **Stop**.

That's the whole interaction we want to preserve. The timer is a single portable Windows executable with native controls, no installer required and no background service.

**[Download v1.0.0 for Windows x64](https://github.com/max5800/Simple-Shutdown-Timer/releases/tag/v1.0.0)** · 142 KiB · portable · unsigned

Choose `SimpleShutdownTimer.exe` under **Assets**. Only the EXE is needed. See the [release notes](docs/release-notes.md) for the checksum, tested systems and limitations.

This is an independent reimplementation, not affiliated with or endorsed by PcWinTech. It does not include the original program. See the [validation notes](docs/validation.md) for results by build and remaining gaps.

## Using the timer

**Save your work first. Closing the window does not cancel a countdown.** The timer makes real system requests. Windows may delay or deny them. Stop cannot withdraw a request already sent.

- Choose **Logoff**, **Reboot**, **Shutdown** (default), **Hibernate** or **Sleep**. A new dialog defaults to Shutdown. No action preference is saved.
- Enter a nonzero duration up to `99:59:59`. Blank fields count as zero. Minutes and seconds must each be below 60. Time asleep or hibernating does not count.
- **Stop** cancels the countdown and keeps the remaining time for editing. Expiry clears the time. **Esc** does nothing in the main dialog. **Ctrl+Q** cancels a pending countdown and quits.
- **Minimize** goes to the taskbar. **Close** or **Alt+F4** hides the window in the notification area. Click the icon or launch the app again without arguments to bring it back. Right-click for **Show Window**, **Stop** while running, or **Exit** (**Stop and Exit** while running).
- If the icon cannot be set up, a running timer minimizes instead; an idle timer exits. If Explorer restarts, a hidden window reappears.

With no timer open, a single `HH:MM:SS` argument starts a **Shutdown** countdown automatically. Use exactly two digits per field, for example `00:45:00`. The literal `/sleepnow` requests sleep immediately, without a countdown. A second command in the same Windows session is rejected, not forwarded to the open timer.

[Preserving 48 KiB of simplicity](docs/preservation.md) — how a double-click could undo Stop, and why hiding a timer needs a reliable way back.

## Build and test

Use Visual Studio 2022 with **Desktop development with C++**, the Windows SDK and CMake 3.21 or newer. From a developer shell in the project root:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The application is `build/Release/SimpleShutdownTimer.exe`. The executable is the only file needed to run the timer. CTest runs separate binaries: the dialog test records requests instead of calling Windows power APIs. The portable core and simulated OS tests also build on Linux with `cmake -S . -B build && cmake --build build && ctest --test-dir build`.

## Project guide

- [Vision](docs/vision.md) — what belongs in the window and what stays out.
- [Behavior specification](docs/specification.md) — reference evidence and deliberate differences.
- [Architecture](docs/architecture.md) — why C++20 and Win32, and how cancellation works.
- [Test plan](docs/testing.md) — from simulated time to real Windows power transitions.
- [Roadmap](docs/roadmap.md) — what must be true before each milestone is complete.
- [Release notes](docs/release-notes.md) — usage, changes and limitations.
- [Application icon](docs/icon.md) — original artwork and sizing checks.
- [Release checks](docs/release.md) — semantic versioning, packaging, verification and manual approval.

Read [AGENTS.md](AGENTS.md) before contributing with a coding agent. The [MIT license](LICENSE) covers our work, not the original program or third-party components.
