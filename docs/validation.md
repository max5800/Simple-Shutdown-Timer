# Prototype validation

This is evidence for a development build, **not release approval**. The [original executable did not run](specification.md#reference-identification), so these results describe this project only.

## Build under test

- Source: `350826004ddb64dc1f2037dff4b3647049a84546`.
- Desktop artifact: x64 MinGW-w64 GCC 14 Release, SHA-256 `0991ca503ae18e81c5f2aa395e770fbcf110c570ac8524ee449b6800c34d6b0e`. The application was launched from read-only media under a standard local user in isolated evaluation guests. No original binaries are distributed here.
- [MSVC workflow](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51647654721): all three configurations passed the portable timer, simulated power adapter and native dialog suites. The MSVC build is distinct from the guest artifact. The analyzer recommends a different shutdown API (C28159); this interactive application uses `ExitWindowsEx` without force flags. No live system actions were requested in CI.
- Local GCC Release and sanitizer-enabled Debug (AddressSanitizer and UndefinedBehaviorSanitizer) passed the timer and simulated power suites.

## Desktop checks on both systems

The guests ran Windows 11 Enterprise Evaluation (26H2 x64 installation media) and Windows 10 Enterprise Evaluation (22H2 x64, build `19045.2006`). Both displayed an expired evaluation notice. These were offline development tests, not a supported-system certification. The exact running Windows 11 revision was not captured.

The following checks passed on both desktops at the guest's default scaling:

- **UI-1, UI-2, UI-3:** The compact dialog opened with Shutdown selected. Minimize and restore worked while idle and during a countdown. A 75-second timer restored with 72 seconds left. Stop restored 75 seconds and the Start button.
- **CLI-1:** `02:30:00` started automatically. Stop restored the supplied duration.
- **Close:** Sending the close message during an active run exited the process. This tests the prototype policy, not the original's behavior.

## Windows 11

- **STOP-1:** A separate 15-second shutdown countdown was stopped with Enter. The guest remained running and the timer stayed idle past its original deadline.
- **OS-1:** Logoff returned to the sign-in screen. Reboot produced a guest reset and a subsequent Windows boot. Shutdown produced a guest shutdown event and the VM exited. These are external observations, not just API success codes.
- **CLI-1, OS-1:** Windows reported no supported standby state. `/sleepnow` showed an error and did not substitute another power action. This does **not** validate successful sleep or resume.

## Windows 10

- **STOP-1:** While a 35-second CLI countdown was running, a second launch opened a separate idle window. Closing that window with Alt+F4 revealed the original countdown at 26 seconds. Enter stopped it. The original window still showed Start and 35 seconds after the old deadline. The guest stayed on.
- **OS-1, unsaved work:** After an eight-second shutdown countdown, Windows identified an unsaved Notepad document as blocking shutdown. Choosing Cancel in Windows returned to the intact test text and Notepad's save prompt. The timer did not force the editor closed. This is a Windows cancellation after dispatch, not a successful Stop inside the timer.
- **OS-1, hibernate:** The hypervisor reported `SUSPEND_DISK` after the eight-second Hibernate timer expired. Starting the guest again from the same disk restored the existing session, including a distinctively titled window left open before hibernation. This demonstrates virtual S4 and session restoration, not standby or a running countdown spanning suspension.
- **OS-1, shutdown:** With the test document closed, a new eight-second shutdown countdown produced a guest shutdown event and the VM exited. Both evaluation guests were confirmed off at the end of testing.

## Remaining validation

- The [reference study](specification.md#questions-for-the-reference-run-m0) is blocked. Do not infer runtime parity from the matching layout or these tests.
- The full [desktop and hardware matrix](testing.md#desktop-and-hardware-matrix) remains open: the four scaling levels, prolonged resource checks, successful standby and wake, physical hibernation and resume, and countdown behavior across suspension. Neither guest offered standby. Logoff and reboot were observed only on Windows 11; hibernation and the unsaved-document case only on Windows 10.
- Before release, test the exact distribution binary on the target systems, record the running OS revisions and scaling, resolve the license decision and review the [release criteria](testing.md#release-evidence). No release artifact has been approved.
