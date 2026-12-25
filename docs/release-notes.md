# Simple Shutdown Timer 1.0.1 — release notes

**Windows x64 · portable · unsigned.** This is an independent open-source successor to [Shane Croft's Simple Shutdown Timer at PcWinTech](https://www.pcwintech.com/simple-shutdown-timer), not an update from the original publisher. No original executable, artwork or code is bundled. [MIT license](../LICENSE).

Set a duration, choose Logoff, Reboot, Shutdown, Hibernate or Sleep, then press **Start**. No installer, background service, network connection or separate Visual C++ runtime is required. The executable contains its license notice.

## Download and verify

From the [v1.0.1 release](https://github.com/max5800/Simple-Shutdown-Timer/releases/tag/v1.0.1), download `SimpleShutdownTimer.exe` (167,936 bytes). `SHA256SUMS` is a separate checksum file, not a runtime dependency. From the download directory in PowerShell, run `Get-FileHash .\SimpleShutdownTimer.exe -Algorithm SHA256` and compare the result with:

```text
5625cfe2b4d1bcd26f74629c3a136ad6735b7a7961b00bf8922e1298121b6e34
```

Do not run the file if the hash differs. The executable is unsigned, so Windows may warn about an unknown publisher.

## Before you start

- **Save your work.** Windows receives a real request at expiry. The timer never forces applications to close, but not every application will prompt you. Once dispatched, Stop cannot withdraw the request.
- **Close hides; Stop cancels.** Minimize uses the taskbar. Close or Alt+F4 normally hides to the notification area. Click the icon or launch again without arguments to recover the window. Stop preserves remaining time. Ctrl+Q cancels a pending countdown and quits. Esc does not cancel.
- Shutdown is the fresh default. Time and action are locked during a run. One timer owns the session. A second command cannot replace the running timer.
- Use `HH:MM:SS` for an automatic Shutdown countdown, up to `99:59:59`. `/sleepnow` requests sleep **immediately**. Invalid command lines are rejected. Time asleep or hibernating does not count towards a countdown.

## What changed and what we checked

[PR #11](https://github.com/max5800/Simple-Shutdown-Timer/pull/11) adds an original clock icon to Explorer, the dialog, the taskbar and the notification area. One 20,772-byte ICO file contains ten sizes from 16 to 256 px. The timer, power actions and runtime dependencies are unchanged.

![The timer with its clock icon on Windows 10](dialog-clock.png)

The [push build](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51832815860) and [PR build](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51832825373) for `27d54c4122feef5279ad1902f716ba29b6353be4` produced the same MSVC x64 Release hash shown above. The EXE contains all ten images and imports only the same Windows libraries as v1.0.0.

We ran that exact EXE as a standard user in isolated Windows 10 22H2 and Windows 11 x64 evaluation guests at 96 DPI. Both showed the clock in the title bar and taskbar, hid the idle dialog on Alt+F4 and restored it with all controls on a second launch. Windows extracted all ten icon sizes on both systems. We did not test a notification-area click in this run.

**DPI test limits.** The small and large icons matched the requested sizes through 80 synthetic `WM_DPICHANGED` messages (96–192 DPI) on each system. The screen stayed at 96 DPI throughout. After this artificial sequence the dialog was blank on both systems; quitting with Ctrl+Q and starting again restored the controls. A Windows 10 comparison reproduced the same zero-sized controls in v1.0.0 and v1.0.1. This checks icon selection, not layout during a real move between monitors with different scaling. That scenario remains unverified.

These were idle desktop checks. We did not repeat live power actions or physical sleep and hibernation tests for this icon patch. See the [v1.0.0 validation record](validation.md#msvc-candidate-100) for the earlier hardware tests and their limits.
