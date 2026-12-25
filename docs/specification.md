# Behavior specification

## Reference identification

PcWinTech's **Simple Shutdown Timer 1.1.2** is the reference. The portable archive lists a 49,152-byte x86 `SimpleShutdownTimer.exe` dated 30 July 2009, file version `1.01.0002`, SHA-256 `10c4daf11fced9b5eb288aeea4cf37d550cf90e179433a47f188e264c8b05dd0`. This identifies the sample, not its safety. See the [validation record](validation.md).

The [publisher's screenshot](https://www.pcwintech.com/files/simpleshutdowntimer.png) shows the fields, button and action order. The [publisher's description](https://www.pcwintech.com/simple-shutdown-timer) documents Stop, automatic start with `02:30:00` and immediate standby with `/sleepnow`. A [2016 walkthrough](https://www.computertrends.cz/clanky/nastavte-si-cas-kdy-se-ma-pocitac-vypnout-2-dil/) corroborates the basic workflow, not the exact build or its behavior when hidden.

## Reference comparison (M0)

The initial launch was blocked. Earlier standard-user observations from a **separate, modified disposable Windows 11 guest** provide partial evidence only. Do not repeat that setup. These observations neither clear the original for use nor establish full compatibility. M0 closes with the distinctions below; the [reference protocol](testing.md#reference-protocol) requires no new execution.

| Question | Historical observation | Decision and reason |
| --- | --- | --- |
| Start and action | Three zeros, Shutdown selected. While counting, the fields were disabled but the list remained available. The effect of changing it mid-run is unknown. | Lock both fields and action so the displayed choice matches the request. Start fresh with Shutdown; do not save preferences in the registry or elsewhere. |
| Stop | A 90-second run stopped at 89 seconds and kept that value. Restart past the old deadline was not verified. | Keep the remainder for reuse. Clear expired time to prevent accidental repeats. |
| Minimize and close | Idle minimize and restore were observed. A close message hid the window even when idle. In one hidden run the countdown went from `2:28` to `0:58`. A tool restored the window; an actual tray click was not verified. | Use the taskbar for Minimize. Allow Close to hide only with a working return path. |
| Keyboard and relaunch | Escape sent to the main window left it visible. A second plain launch exited without revealing a hidden window. Physical shortcuts and focus order remain unknown. | Keep Escape neutral. Give users a predictable quit shortcut and let a plain launch recover the timer. |
| Input | Programmatically set fields, not typing or paste: 60 seconds carried into minutes; some empty or malformed values produced runtime errors. `123` hours counted down. No general conversion rule or zero-time behavior was established. | Treat blanks as zero. Bound the fields and reject invalid values rather than guessing a duration. |
| CLI | `00:02:00` and `0:2:0` started; `00:02:99` became `00:03:39`. `abc` did not start. | Require the documented fixed-width form and valid ranges so mistakes cannot silently schedule a different interval. |
| Power and resume | The `/sleepnow` record does not establish a specific power state or resume. Suspended-time accounting is unknown. | Request Sleep only. Count awake time to avoid an overdue action immediately on wake. |

## Requirements for this project

These are acceptance criteria, not test results.

| ID | Expected behavior |
| --- | --- |
| UI-1 | One compact native dialog: hours, minutes, seconds, Start. Below Start offer Logoff, Reboot, Shutdown (default), Hibernate and Sleep, in that order. |
| UI-2 | Start in place. Lock duration and action, display remaining time and change Start to Stop. Stop returns the remaining whole seconds, rounded up, to editable fields. Expiry leaves zero. |
| UI-3 | Minimize to the taskbar. Close or Alt+F4 hides to the notification area without stopping. If setup fails, minimize while running or exit if idle. Reveal a hidden dialog on Explorer restart. |
| UI-4 | Click the icon or launch without arguments to reveal the window. The tray menu offers Show Window and Exit when idle; while running, Show Window, Stop (also reveals) and Stop and Exit. Escape in the main dialog does nothing. Ctrl+Q cancels and quits. |
| TIME-1 | Accept zero to two ASCII digits per dialog field; blank means zero. Require a total from `00:00:01` through `99:59:59`, minutes and seconds each 0–59. Never normalize overflow. A rejected paste blocks Start until that field is edited. |
| TIME-2 | Ignore wall-clock and time-zone changes and exclude sleep and hibernation. Never fire early or twice. Visibility does not affect timing. |
| STOP-1 | A cancelled run cannot dispatch after restart, a stale tick or resume. A double-click on Stop cannot rearm Start. A quick Stop after Start must work. |
| OS-1 | Request only the selected action. Report errors without retry, substitution or forced application closure. |
| CLI-1 | A single nonzero `HH:MM:SS` argument (two ASCII digits each, same ranges) starts Shutdown. Only the exact `/sleepnow` requests immediate Sleep. Reject malformed or extra arguments without scheduling anything. |
| CLI-2 | One owner per Windows session. Reject a second valid command even when idle. Activation carries no arguments and cannot replace a pending request. |

**Cancellation boundary:** Stop can cancel a pending countdown. Once the timer commits to the OS request, it must not report successful cancellation. Acceptance by Windows does not prove that the transition completed.
