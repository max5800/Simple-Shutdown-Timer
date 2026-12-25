# Validation by build

**Not release approval.** Historical measurements below are tied to the named builds. In particular, closing, Escape, relaunch and Stop changed after the third development build. Do not use the historical outcomes as instructions for the new timer.

## MSVC candidate 1.0.0

**Test identity, not a release checksum.** The application sources are at `13894a76714266b081840a094170f6e2222f7a03`. The [push](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51810629742) and [pull request](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51810635715) produced the same x64 Release hash. Commit `4a6a62dd74b496a3cf16d5fe27545f8195c833dd` only retained the [checked pair](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51811096436) temporarily. The validation upload is not part of the normal workflow. The artifact digest, EXE, checksum file and read-only test media were checked separately.

- `SimpleShutdownTimer.exe`, 145,408 bytes, version 1.0.0, MSVC 19.44.35230.0, static runtime. SHA-256 `5e9fefb57beace4f77879f128b4187ee4c4559d6d7845a940cd22c53afcfc149`.
- Only Windows imports: `SHELL32`, `USER32`, `COMCTL32`, `ADVAPI32`, `POWRPROF`, `KERNEL32` and `api-ms-win-core-realtime-l1-1-1`. No delay imports, PDB reference or overlay. Embedded MIT notice; no Authenticode signature.
- **TIME-1/2, STOP-1, OS-1:** timer, simulated power adapter and recording dialog suites passed Debug with analysis, Release and AddressSanitizer in both Windows workflows. Linux Debug and Release passed the portable suites. The checked package rejected a deliberately corrupted checksum. MSVC analysis still recommends `InitiateSystemShutdownEx` (C28159). We intentionally use `ExitWindowsEx` for the interactive session without force flags or a second OS countdown. API acceptance is not evidence of completion.
- **Independent code review:** clipboard shortcuts and activation while the tray menu is open were corrected. A further review identified that starting and stopping within one fractional millisecond could add a displayed second. The new regression failed before the fix. Remaining time is now capped at the requested duration without moving the deadline. The dialog also moves focus before disabling a focused control. The corrective diff was independently rechecked; this was code review, not hardware certification.

### Desktop and single-instance checks

On 25 December 2026 the same EXE ran from read-only media as a standard user without installing a runtime in isolated x64 Windows 10 22H2 (`19045.2006`) and Windows 11 (`26300.9457`) evaluation guests. Both displayed expired evaluation notices. These tests are evidence for these two images, not current support certification. The test tools were separate processes, not linked to the application.

| Scale | Measured window DPI | Outer window, both guests | UI-1/2/3 and recovery |
| --- | ---: | --- | --- |
| 100% | 96 | 429 × 107 | Pass |
| 125% | 120 | 490 × 137 | Pass |
| 150% | 144 | 612 × 169 | Pass |
| 200% | 192 | 793 × 215 | Pass |

The 100% dialog crops below exclude the desktop. Windows 10, then Windows 11:

![Windows 10: idle timer with Shutdown selected](dialog-windows-10.png)

![Windows 11: idle timer with Shutdown selected](dialog-windows-11.png)

All eight single-display checks showed the fields, labels, action and button without visible clipping or overlap. The new layout includes an explanation of Close, Stop and Ctrl+Q. MSAA exposed Hours, Minutes, Seconds, Start and Action. Focus began on Hours and Tab followed that order, wrapping to Hours. Each two-hour run stopped at `1:59:59`, stayed fixed and retained the value through minimize, restore, Close and relaunch. Both profiles were returned to 96 DPI and rechecked. This was not a live move between monitors, a full screen-reader test or a UI Automation certification.

**CLI-2:** With two launches in quick succession, one owner survived on each OS. In 24 further hide/relaunch cycles per guest, the second process exited successfully, the same window and owner returned, and a process snapshot with image-path and handle checks found just one live timer. An earlier build had failed an immediate job-count assertion. We reproduced the transient count of two even with the new EXE: the second process handle was already signaled, but the job still counted it. At 250 ms all 48 samples counted one. The original failed observation was not used as a pass.

**UI-3/4:** A separate probe launched a two-hour CLI countdown and verified progress while hidden. A synthetic notification opened the real Windows popup menu. Plain relaunch during the menu restored the running timer. Show, Stop, a simulated `TaskbarCreated` notification and Exit all worked on both desktops. The notification check does not claim an actual Explorer restart.

### Keyboard, cancellation and resources

**TIME-1, CLI-1/2, STOP-1, UI-2/4:** Guest keyboard input and clipboard tests on both systems rejected a zero duration, multi-line Ctrl+V and Shift+Insert, three-digit paste and starting with an old value after a rejected paste. Editing the field allowed a valid start. Enter toggled Start and Stop. Escape left the run intact, Alt+F4 hid it and a plain launch recovered it. A second `01:10:00` or `/sleepnow` returned an error without replacing the active Shutdown countdown. Ctrl+Q ended the active process. `abc`, `00:00:00` and an extra argument all exited with code 2. Stopping a separate nine-second CLI countdown left eight seconds editable, still idle beyond its original deadline on both desktops.

Each EXE was sampled 2.5 seconds after cycles 50, 300 and 550 of a Start/Stop loop at 96 DPI. All three samples on each OS were identical:

| Guest | Process handles | GDI objects | USER objects | Private memory (KiB) |
| --- | ---: | ---: | ---: | ---: |
| Windows 10 | 169 | 21 | 26 | 1,816 |
| Windows 11 | 167 | 21 | 26 | 1,916 |

These are short stability checks, not a long-term leak or battery-life study. The tray and active-window paths can allocate additional resources.

In separate 12-second samples, process CPU time as a fraction of one logical core was below measurement resolution on Windows 10 in all four states. On Windows 11 it was 0.260% while counting visibly and 0.521% minimized, with no measurable CPU time idle or hidden. These short intervals do not establish zero cost. On each desktop Enter from the action list moved focus to Stop, a second Enter cancelled, and counting continued when minimized or hidden.

**UI-4, Explorer:** An automated attempt to click the rectangle reported for the icon failed on both desktops. Instead, we opened the notification overflow, identified the running timer by its tooltip and clicked the actual icon with guest pointer input. The window returned with Stop and `1:56:15` on Windows 10 and `1:55:57` on Windows 11. These are separate trials, not a pass for the automated locator.

**UI-3, actual shell restart:** On Windows 11 we hid the running timer and restarted Explorer in the isolated session. While Explorer was absent, the tray was unavailable. Starting Explorer from Task Manager produced a different shell process ID and the timer returned without another application launch at `1:47:43`. Clicking Stop restored Start with `1:46:20` editable. A preliminary attempt without a confirmed hidden window or changed shell ID was excluded. Windows 10 received only the simulated restart notification.

### Live integration on the candidate

The following requests came from the tested MSVC executable, not the recorder. Timed actions used eight seconds. We checked the action before starting it and observed the guest from outside. OS transition time is not a measurement of timer accuracy.

| Case | Expected and observed | Scope |
| --- | --- | --- |
| OS-1 · Logoff | Windows 11 returned to sign-in. | Guest session |
| OS-1 · Reboot | Guest-initiated reset followed by a Windows boot and the test user signing in again. | Windows 11 |
| OS-1 · Shutdown | With the test document closed, both guests reported guest-initiated shutdown and exited. Both were confirmed off. | Windows 10 and 11 |
| OS-1 · Hibernate | The host recorded `SUSPEND_DISK`. The same disk resumed with the marked console window and the idle timer showing zero. | Windows 10, virtual S4 |
| CLI-1, OS-1 · Sleep | Both `/sleepnow` and the Sleep countdown reported that sleep was unavailable. The dialog returned to zero after the timed request. No substitute action observed. | Windows 11, failure path only |
| OS-1 · Unsaved work | Notepad blocked shutdown. Selecting Cancel in Windows returned to the unsaved test text and save prompt. The first attempt captured only the lock screen after the click; the repeat confirmed the text. | Windows 10, not a guarantee about other applications |

Windows owns cancellation **after** dispatch. The timer did not force the editor closed. Save work before starting any timer: not every application blocks shutdown.

### A running countdown across virtual S4

**TIME-2, STOP-1:** Separately from the Hibernate action, an external observer launched a 75-second Shutdown timer on Windows 10. Windows was asked to hibernate independently. In each trial the host recorded `SUSPEND_DISK`, then resumed the same disk. The observer kept the original process handle and checked the same process ID, the visible countdown, wall time and Windows awake time. All values below are seconds from start or displayed seconds remaining, not wake latency.

| Resume relative to original wall deadline | Last before / first after | Wall / awake at first sample after | Last before Stop / editable after Stop | Explicit exit |
| --- | --- | --- | --- | --- |
| Before | 70 / 70 | 53.094 / 5.965 | 64 / 64 | Confirmed |
| After | 70 / 70 | 92.658 / 5.977 | 64 / 64 | Confirmed |

Neither run dispatched on resume. Counting continued, Stop retained the remainder and the process exited within five seconds. An initial setup attempt with an existing idle instance correctly rejected the second command and did not enter the trials. These results do not establish physical sleep or hibernation behavior.

### Physical standby and hibernation

On 25 December 2026 we verified the candidate's SHA-256 on a physical Windows 11 Pro x64 desktop reserved for these tests. It ran without elevation on [Windows 11 26H2](https://learn.microsoft.com/en-us/windows/release-health/windows11-release-information), build `26300.10251` (December servicing, not the latest out-of-band build). Windows reported support for S3 and S4, not Modern Standby. No power policy changes were needed.

**OS-1:** An eight-second Sleep timer entered S3. A separate eight-second Hibernate timer entered S4. In both cases the same process returned with zero time and Start available, then exited normally. We checked loss and recovery of connectivity from another machine and matched each transition to Windows Kernel-Power events 42 and 107 and Power-Troubleshooter event 1. The requested and effective states agreed; only S4 recorded hibernation image writes and reads. These were timed dialog actions, not a successful `/sleepnow` test.

**TIME-2, STOP-1:** In four separate trials we armed a 45-second **Sleep** countdown, then requested S3 or S4 from outside the application. We chose Sleep rather than Shutdown to limit the consequences of a failed cancellation. The observer checked the same process and dialog across each transition. Wall and awake times below are seconds since starting the countdown at the first sample after resume, not wake latency. The other columns show displayed seconds remaining.

| State | Resume vs. wall deadline | Wall / awake | Before / after suspension | Before / after Stop |
| --- | --- | --- | --- | --- |
| S3 | Before | 15.245 / 6.238 | 44 / 39 | 37 / 37 |
| S3 | After | 57.092 / 5.942 | 44 / 40 | 37 / 37 |
| S4 | Before | 37.508 / 6.049 | 44 / 39 | 37 / 37 |
| S4 | After | 72.610 / 5.860 | 44 / 40 | 37 / 37 |

All four timers continued counting awake time. None dispatched on resume, even when more than 45 seconds had elapsed. Stop restored Start and preserved the remaining time through a second check 1.5 seconds later. Explicit Exit ended each process. The six trials produced six matched power transitions. A fresh check confirmed no remaining test task, test directory or timer process.

## Reference comparison

The initial launch failed. Later, a separate modified Windows 11 evaluation guest yielded limited standard-account observations for the [identified reference](specification.md#reference-identification). This was not an unmodified environment or a safety clearance. The [comparison and decisions](specification.md#reference-comparison-m0) distinguish setting text and sending window messages from typing, clicking an icon or observing a completed power transition. No additional reference run is required for this baseline.

The 13 field cases included blank, malformed, signed, overflowing and valid values. In the 90-second case Stop left 89 seconds after the first tick. Two hidden runs were sampled for 45 and 90 seconds. A second plain launch exited without revealing the first window. Four command lines were observed with the main form; the separate immediate-sleep trial ended without evidence identifying the power state. Neither full parity nor safety of the reference is claimed.

## First desktop build (24 December 2026)

- Source: `350826004ddb64dc1f2037dff4b3647049a84546`, using `QueryUnbiasedInterruptTime`. The live transition results below apply to this build.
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

## Offline reference check

On 25 December 2026 the same original EXE identified in the [specification](specification.md#reference-identification) was checked as data, not launched. Its PE security directory contained no embedded signature. That is not evidence of malware.

- After verifying the Microsoft signature on the offline update, Defender intelligence changed from `1.437.1.0` to `1.467.164.0` (engine `1.1.26110.10`). Real-time protection remained enabled. A custom scan of the EXE and companion DLL from read-only media recorded a **new** detection event for the EXE, `Trojan:Win32/Pomal!rfn`, distinct from the original launch block.
- ClamAV 1.5.5 with daily database 28221 reported no detections in the portable archive, its EXE or its companion DLL. Neither scan uploaded a sample.
- **Decision:** keep the reference blocked. Scanner disagreement does not establish a false positive or prove what the executable would do. No exception was added in this scan environment. Do not run this file for the comparison.

## Historical reference evidence

On 25 December 2026 we checked two captures of the publisher's portable ZIP in the [Internet Archive index](https://web.archive.org/cdx/search/cdx?url=www.pcwintech.com/files/setups/simple_shutdown_timer_setup_v1.1.2.zip&output=json&filter=statuscode:200&collapse=digest). We compared the contents as data, without executing them.

- **30 January 2010:** the EXE matched the current 49,152-byte [reference](specification.md#reference-identification) byte for byte. The readme also matched by SHA-256.
- **2 February 2013:** the entire ZIP matched the current download byte for byte (SHA-256 `6de65ba88f8dd4c55daaa5f692c5ac774e8fb275fb50b8bb8dc70d5493eb0cdd`). Compared with 2010, the file list added `MSSTDFMT.DLL` without changing the EXE or readme. This argues against a recent replacement of the EXE. It is not a signature or a safety verdict.

We looked up the EXE hash in existing public records. We did not submit any files. The separate installer is not the portable executable.

- [FileScan's reputation lookup](https://www.filescan.io/api/reputation/hash?sha256=10c4daf11fced9b5eb288aeea4cf37d550cf90e179433a47f188e264c8b05dd0) listed zero detections out of nine on 29 March 2020. The [Hybrid Analysis summary](https://www.hybrid-analysis.com/sample/10c4daf11fced9b5eb288aeea4cf37d550cf90e179433a47f188e264c8b05dd0) listed four out of 25 when consulted. The panels and dates differ. These counts are not independent votes or a probability of infection.
- The [Windows 7 report, 21 July 2020](https://www.hybrid-analysis.com/sample/10c4daf11fced9b5eb288aeea4cf37d550cf90e179433a47f188e264c8b05dd0/5f16eaa02bb02b22b44b8124) classified the sample as malicious. Both indicators at that severity cite antivirus results rather than two observed malicious actions. Other findings include a reported write into the process's own module. We have not established the cause.
- The [Windows 10 report, 5 April 2025](https://www.hybrid-analysis.com/sample/10c4daf11fced9b5eb288aeea4cf37d550cf90e179433a47f188e264c8b05dd0/67f1901eed0653ff9300ba80) recorded “no specific threat”. Text extracted from its screenshot includes `MSSTDFMT.DLL` and “registered.” This suggests a possible startup problem, not proof that the main dialog worked. Both reports list zero network connections, but the newer report also includes TLS observations without a clear process attribution. We cannot conclude that the application never connected.

Neither report demonstrates Start, minimize, restore or Stop. We have stronger evidence for the sample's history, but those reports provide no direct compatibility result or basis for declaring the detection a false positive.

## Input safety follow-up (25 December 2026)

Source `8bf839e9284b11c0490110d73b12a03b0c3f73e9`, x64 MinGW-w64 GCC 14 Release, SHA-256 `3ffd51691639b081b2c6c812521eddfe9f9232d47c8f0384949102df6e8d2552`. This build switched to `QueryUnbiasedInterruptTimePrecise`. All three desktop EXEs are development builds, not MSVC distribution artifacts.

A native dialog linked to a recording adapter received the same synthetic input before and after the fixes on Windows 11. The recorder supplied clipboard text and counted error callbacks instead of opening message boxes. No real power request was possible in that recorder.

| Case | Before | After |
| --- | --- | --- |
| STOP-1: second click in a Windows double-click on Stop | A new countdown started | Stayed idle; a rapid Stop after Start still worked |
| TIME-1: replace five seconds with multiline clipboard text, then Start | The previous five seconds started | Error reported; no start until the rejected field was edited |

Regression tests also exercise opening the timer with a duration and pressing Escape, releasing the mouse across expiry, and rounding fractional clock samples. Local Release and Debug with AddressSanitizer and UndefinedBehaviorSanitizer passed both portable suites.

## MSVC verification of the revised code

The [pull request](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51767055863) and [push](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51767050771) workflows for `46bc203b5531173fd88732b96cf79635cb5d1c24` passed all six jobs. Debug with static analysis, Release with import inspection and RelWithDebInfo with AddressSanitizer each passed all three suites. The application and test sources are unchanged from `8bf839e`; the subsequent changes affect MSVC linking and the import check only.

The initial MSVC link failed to resolve the precise clock. Linking the desktop library before MinCore kept ordinary desktop imports on `kernel32.dll`. The Release check now also recognizes exactly `api-ms-win-core-realtime-l1-1-1.dll`, the [Windows API set](https://learn.microsoft.com/en-us/windows/win32/apiindex/windows-apisets) used for the precise clock. Both Release jobs reported that contract. The MinGW test EXE imports `QueryUnbiasedInterruptTimePrecise` through the same contract. This is not a wildcard exception for API sets or a request to ship a DLL.

## Desktop scaling and short resource checks

The revised x64 desktop build (`8bf839e`) ran as a standard user on Windows 10 22H2 (`19045.2006`) and Windows 11 (build `26300.9457`) at 1280 × 800. Both were isolated evaluation guests. We checked system and window DPI after each sign-in rather than relying on the requested scale. The table gives outer window sizes in pixels, not client-area sizes.

| Scale | DPI | Windows 10 | Windows 11 | UI-1 through UI-3 |
| --- | ---: | --- | --- | --- |
| 100% | 96 | 419 × 97 | 419 × 97 | Pass on both |
| 125% | 120 | 478 × 125 | 478 × 125 | Pass on both |
| 150% | 144 | 596 × 153 | 596 × 153 | Pass on both |
| 200% | 192 | 773 × 195 | 773 × 195 | Pass on both |

At each scale the fields, action list and button were readable without visible overlap. The idle window minimized and restored. A running `2:34:56` countdown returned at `2:34:51`; Stop restored `2:34:56` and Start. The process exited normally. This was a single-display check, not a live move between monitors. The three Windows test suites passed at each scale on Windows 10 and at default scaling on Windows 11. The separate input recorder also confirmed both fixes at all four scales on Windows 10.

We repeated Start, minimize, restore and Stop ten times per combination, except for 150 cycles on the revised Windows 11 build at 96 DPI. The following samples compare the start of the loop with eight seconds after it ended, at 96 DPI only. The earlier Windows 10 series is included separately because it used a different EXE.

| System and build | Cycles | Handles | GDI objects | USER objects | Private memory (KiB) |
| --- | ---: | --- | --- | --- | --- |
| Windows 10, first | 150 | 167 → 168 | 22 → 23 | 24 → 24 | 1,888 → 1,888 |
| Windows 10, revised | 10 | 173 → 173 | 22 → 23 | 24 → 24 | 1,908 → 1,908 |
| Windows 11, revised | 150 | 172 → 173 | 36 → 23 | 25 → 24 | 2,056 → 2,060 |

On Windows 11 the revised process had 173 handles at cycles 50, 100 and 150. Private memory at those points was 2,128, 2,064 and 2,064 KiB. We did not observe sustained growth in that short run. This does not establish long-term stability or rule out leaks.

## End of the scaling checks

Both test profiles were restored to their original scaling and verified at 96 DPI. On Windows 11 the revised MinGW build completed an eight-second Shutdown countdown. The external observer received a guest-initiated shutdown event 16.7 seconds after the start input. That interval includes Windows shutting down; it is **not** an estimate of countdown accuracy. Both guests were confirmed off afterwards.

## Countdown across virtual hibernation

On 25 December 2026 we tested a running Shutdown countdown on Windows 10 22H2 x64 (`19045.2006`). Unlike the first build's Hibernate action, **Windows was asked to hibernate independently of the timer**. We used the revised build (`8bf839e`) and a third build with a close fix: `15b53055289af7907ae857eca337f367f8ff5948`, x64 MinGW-w64 GCC 14 Release, SHA-256 `ffcc2f94ea8122efd31f421ffabae9b9a6bc2232539c11d28315ff5d0f47b184`.

A separate observer in the guest launched the EXE from read-only media with `00:01:15`. It retained the process handle and sampled the controls, wall time and Windows awake time. The host recorded `SUSPEND_DISK` and restarted the same guest from the same disk. All values are in seconds. Wall and awake times are measured from the launch attempt; the displays show time remaining. These are samples, not measurements of wake latency or subsecond timer accuracy.

| Build | Last display before S4 | First display after S4 | Wall / awake at first sample after S4 | Last display before Stop | Stop restored | Process exited within 5 s of synchronous close |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `8bf839e` | 70 | 70 | 96.150 / 6.059 | 64 | 75 | No |
| `15b5305` | 70 | 70 | 93.965 / 5.974 | 64 | 75 | Yes |
| `15b5305` | 71 | 70 | 52.977 / 5.471 | 65 | 75 | Yes |

The first two runs resumed after the original wall-clock deadline. The third resumed before it. In that run the last pre-suspend sample was at 4.953 seconds of awake time and the next at 5.471 seconds. That crosses a displayed second, even though about 48 seconds passed on the wall clock between samples. In all three trials the same countdown continued without an immediate shutdown. This tests virtual S4, not physical hibernation, S3 standby, Modern Standby or the original software.

**Close regression.** We reproduced the failure without S4 on an idle dialog. Posting `WM_CLOSE` exited normally. Sending it synchronously from another process destroyed the window but left the process alive after five seconds. A `WM_NULL` message then released it. The close handler could run inside `GetMessage` without ending the wait. The fix posts `WM_QUIT` after successful destruction. The same external observer confirmed process exit for both close methods without another message.

At that revision the native test checked for the quit signal on close and Escape and separately sent a close from another thread. The same signal assertion failed against the earlier dialog and passed against the fix. All three Windows suites passed in the guest. The [pull request](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51776119253) and [push](https://github.com/max5800/Simple-Shutdown-Timer/actions/runs/51776113202) MSVC workflows for `15b5305` each passed all three suites in all three configurations. The earlier Windows 11, scaling and resource results were not repeated with this EXE.

## Remaining validation

Only the [candidate section](#msvc-candidate-100) applies to these bytes. The [physical checks](#physical-standby-and-hibernation) cover one Windows 11 desktop with S3 and S4. They do not establish Modern Standby behavior, successful immediate sleep via `/sleepnow` or compatibility with every firmware configuration. Multi-monitor transitions, a full screen-reader session and extended resource use remain unverified. MSAA name checks passed; a separate automation probe also returned generic panes for a standard Windows dialog and is inconclusive. The [release gates](roadmap.md) remain separate from this record.
