# Simple Shutdown Timer 1.0.0 — draft release notes

**Windows x64 · portable · unsigned · not published.** This is an independent open-source successor to [Shane Croft's Simple Shutdown Timer at PcWinTech](https://www.pcwintech.com/simple-shutdown-timer), not an update from the original publisher. No original executable, artwork or code is bundled. [MIT license](../LICENSE).

Set a duration, choose Logoff, Reboot, Shutdown, Hibernate or Sleep, then press **Start**. No installer, background service, network connection or separate Visual C++ runtime is required. The executable contains its license notice.

## Before you start

- **Save your work.** Windows receives a real request at expiry. The timer never forces applications to close, but not every application will prompt you. Once dispatched, Stop cannot withdraw the request.
- **Close hides; Stop cancels.** Minimize uses the taskbar. Close or Alt+F4 normally hides to the notification area. Click the icon or launch again without arguments to recover the window. Stop preserves remaining time. Ctrl+Q cancels a pending countdown and quits. Esc does not cancel.
- Shutdown is the fresh default. Time and action are locked during a run. One timer owns the session. A second command cannot replace the running timer.
- Use `HH:MM:SS` for an automatic Shutdown countdown, up to `99:59:59`. `/sleepnow` requests sleep **immediately**. Invalid command lines are rejected. Time asleep or hibernating does not count towards a countdown.

## Verification and limits

Use the [candidate record](validation.md#msvc-candidate-100) for the exact build, SHA-256, tested Windows versions and outcomes. Only the EXE is needed to run it. Compare its SHA-256 with the independently trusted release record and `SHA256SUMS` before use. A matching hash is not a publisher signature. Do not disable Windows protections.

Power availability depends on hardware, policy and firmware. On one [physical Windows 11 desktop](validation.md#physical-standby-and-hibernation), timed Sleep and Hibernate entered S3 and S4. Running timers resumed and could be stopped in both states. Modern Standby was not available. Desktop samples do not certify every Windows edition, display, assistive technology or long-running workload. See [usage](../README.md#using-the-timer), [intentional differences](specification.md#reference-comparison-m0) and [updating or rolling back](release.md#updating-or-rolling-back).
