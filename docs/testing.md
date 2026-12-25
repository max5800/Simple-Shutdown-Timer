# Test plan

This is a plan, not a record of passing tests. Use the IDs in the [specification](specification.md) to connect tests to behavior.

## Reference protocol

M0 is a review of the publisher's material and limited historical observations, not a request to run the original. The initial launch was blocked. A separate, modified disposable guest yielded partial standard-user observations. Do not repeat that setup or treat the observations as safety clearance.

For each case, distinguish documented behavior, observed results and unknowns. A window message is not a physical keypress; restoring a window with a tool is not a tray click. Record the product decision and its reason in the [comparison](specification.md#reference-comparison-m0). Test the candidate against those decisions, not against guesses about the original.

## Automated checks

Windows CI builds MSVC Debug with static analysis, Release with import inspection, and RelWithDebInfo with AddressSanitizer on pushes and pull requests. Inspect release imports for unexpected runtime dependencies. Use a fake clock and a recording adapter, never live OS power actions. A hosted runner is not evidence of Windows desktop compatibility.

| Case | Expected result |
| --- | --- |
| TIME-1, CLI-1: invalid totals, overflow, variable-width CLI fields, extra arguments | No power request. The explicit `/sleepnow` path alone requests immediate sleep in the recorder. |
| TIME-1: blank hours, one minute, blank seconds; then `99:59:59` | Accept 60 seconds and the maximum. Reject 60 in either lower field without carrying. |
| TIME-2: advance a long countdown to just before, at and past expiry; deliver duplicate ticks | Zero requests before the deadline, exactly one at or after it. No real-time wait. |
| TIME-2: jump the wall clock, change time zone and delay UI ticks | The monotonic deadline remains unchanged. |
| TIME-1: select a valid field and paste multiple lines, then press Start | Report the rejection. Do not start with the previous value until that field is edited. |
| TIME-2: start at a rounded-up 2 ms and immediately sample at 1 ms | Keep one second and `99:59:59` unchanged. The deadline must not move. |
| UI-2: Enter from the closed action list; Enter on Stop; expire with focus on Stop | Focus moves to Stop before locking the list. Enter cancels. On expiry move focus to Hours before disabling Stop. |
| STOP-1: double-click Stop; also press Stop before dispatch and release after it | Neither the second click nor the late release starts a new countdown. A quick Stop following Start still works. |
| STOP-1: stop A immediately before expiry, start B with a different action, then deliver A's stale tick | A never fires. Only B's action is recorded, once, at B's deadline. |
| STOP-1: deliver expiry before Stop, then repeat both events | One request. No false cancellation success. |
| UI-2, STOP-1: stop a 90-second run after one second; separately expire it | Stop leaves 89 seconds editable. Expiry leaves zero, including after an adapter error. |
| UI-3, UI-4: simulate Close while running and idle; vary icon setup success | Hide only on success. On failure minimize while running or quit when idle. Escape never cancels or hides the dialog. |
| UI-4, STOP-1: exercise tray Stop, explicit exit and Ctrl+Q | Stop reveals the editor. Exit terminates the message loop. No cancelled run fires past its old deadline. |
| CLI-2: simulate competing launches, including a second `/sleepnow` | Only one owner. A plain launch reveals the dialog; a command may reveal the dialog but cannot change the run or cause an extra request. |
| OS-1: simulate denied permission or an unavailable power state | A visible failure, no retry and no fallback action. |

Exercise repeated start/stop and minimize/restore cycles; check for growing handle counts and memory use.

## Desktop and hardware matrix

| Target | Coverage |
| --- | --- |
| Windows 11, current supported build | Primary desktop target. Record exact build and architecture for each release candidate. |
| Windows 10 22H2 | Legacy compatibility check in isolation, not a claim of ongoing OS support. |
| Dedicated physical Windows test machine | Sleep, hibernate and resume on supported hardware. Record unavailable power states as untested, not passed. |

On both desktop targets, launch the release EXE alone as a standard user without development tools. Check UI-1 through UI-4 at 100%, 125%, 150% and 200% scaling. Verify keyboard navigation, readable labels, countdown visibility, restore and Stop. Use a recording build for disruptive edge cases. Verify the following separately in idle and running states:

- Compare taskbar Minimize with Close and Alt+F4. Restore by icon click, **Show Window** and plain relaunch in separate trials. Restart Explorer with the dialog hidden; confirm that the window returns.
- Check the tray menu, Ctrl+Q and Escape with focus in different controls. Stop, restart and wait past the old deadline. Check that the selected action is fixed while running and resets to Shutdown on a fresh process.
- Try a second command with the recorder. Confirm rejection, unchanged duration and action, and no extra dispatch. Check simultaneous launches in the same Windows session.

Test a running countdown separately from a timer that requests hibernation. Suspend the system externally and resume both before and after the wall-clock deadline in separate trials. Record the power state, elapsed wall and awake time, and the same process’s remaining time before and after. Check that counting resumes, Stop keeps the remainder and explicit exit ends the process. Report virtual S4 separately from physical sleep or hibernation.

Only use disposable test sessions for real shutdown, reboot and logoff. Verify the actual transition from outside the guest, not just the API result. Test an application with an unsaved dummy document; do not force-close it. Check cancellation by waiting beyond the old deadline. Never run disruptive tests on shared CI or a working desktop.

## Release evidence

Earlier development builds in the [validation record](validation.md) are not candidate evidence. Follow the [packaging checks](release.md). For each candidate record commit, artifact hash, environment, case ID, expected and actual outcome, and pass/fail/not tested. Link the sanitized results from the release notes. Do not ship with an unresolved unintended action, failed cancellation or duplicate dispatch. Explain skipped cases and limit compatibility claims to what was verified. Compare independent clean builds before describing a release as reproducible.
