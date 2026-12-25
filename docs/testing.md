# Test plan

This is a plan, not a record of passing tests. Use the IDs in the [specification](specification.md) to connect tests to behavior.

## Reference protocol

Use a disposable, isolated Windows VM with a clean snapshot, no personal data, no shared folders and no active work. Record the publisher URL, reference version, file hash, Windows edition/build and display scaling. Only run a trusted, cleared reference as a standard user. The [current sample is blocked](specification.md#reference-identification); do not retry it or weaken protection. Treat even invalid inputs as capable of triggering an immediate action.

Work through the [M0 cases](specification.md#questions-for-the-reference-run-m0) one at a time. Capture exact steps, initial state and result. Use an external observer for actions that end the session. Revert to the snapshot between disruptive cases. Keep only sanitized observations in the repository. Repeat the same cases against the new executable under matching conditions.

## Automated checks

Windows CI builds MSVC Debug with static analysis, Release with import inspection, and RelWithDebInfo with AddressSanitizer on pushes and pull requests. Inspect release imports for unexpected runtime dependencies. Use a fake clock and a recording adapter, never live OS power actions. A hosted runner is not evidence of Windows desktop compatibility.

| Case | Expected result |
| --- | --- |
| TIME-1, CLI-1: malformed, empty, zero and overflowing durations | No power request. The explicit `/sleepnow` path alone requests immediate sleep in the recorder. |
| TIME-2: advance a long countdown to just before, at and past expiry; deliver duplicate ticks | Zero requests before the deadline, exactly one at or after it. No real-time wait. |
| TIME-2: jump the wall clock, change time zone and delay UI ticks | The monotonic deadline remains unchanged. |
| TIME-1: select a valid field and paste multiple lines, then press Start | Report the rejection. Do not start with the previous value until that field is edited. |
| STOP-1: double-click Stop; also press Stop before dispatch and release after it | Neither the second click nor the late release starts a new countdown. A quick Stop following Start still works. |
| STOP-1: stop A immediately before expiry, start B with a different action, then deliver A's stale tick | A never fires. Only B's action is recorded, once, at B's deadline. |
| STOP-1: deliver expiry before Stop, then repeat both events | One request. No false cancellation success. |
| STOP-1: close a running dialog or press Escape; separately send `WM_CLOSE` from another thread while idle | The timer stops, the window is destroyed and the message loop exits without further input. No new request is recorded. |
| OS-1: simulate denied permission or an unavailable power state | A visible failure, no retry and no fallback action. |

Revisit the close and resume cases after M0. Exercise repeated start/stop and minimize/restore cycles; check for growing handle counts and memory use.

## Desktop and hardware matrix

| Target | Coverage |
| --- | --- |
| Windows 11, current supported build | Primary desktop target. Record exact build and architecture for each release candidate. |
| Windows 10 22H2 | Legacy compatibility check in isolation, not a claim of ongoing OS support. |
| Dedicated physical Windows test machine | Sleep, hibernate and resume on supported hardware. Record unavailable power states as untested, not passed. |

On both desktop targets, launch the release EXE alone as a standard user without development tools. Check UI-1 through UI-3 at 100%, 125%, 150% and 200% scaling. Verify keyboard navigation, readable labels, countdown visibility, restore and Stop. Check a second launch and closing the window against the chosen policies.

Test a running countdown separately from a timer that requests hibernation. Suspend the system externally and resume both before and after the wall-clock deadline in separate trials. Record the power state, elapsed wall and awake time, and the same process’s remaining time before and after. Check that counting resumes, Stop restores the duration and closing exits the process. Report virtual S4 separately from physical sleep or hibernation.

Only use disposable test sessions for real shutdown, reboot and logoff. Verify the actual transition from outside the guest, not just the API result. Test an application with an unsaved dummy document; do not force-close it. Check cancellation by waiting beyond the old deadline. Never run disruptive tests on shared CI or a working desktop.

## Release evidence

For each candidate record commit, artifact hash, environment, case ID, expected and actual outcome, and pass/fail/not tested. Link the sanitized results from the release notes. Do not ship with an unresolved unintended action, failed cancellation or duplicate dispatch. Explain skipped cases and limit compatibility claims to what was verified. Compare independent clean builds before describing a release as reproducible.
