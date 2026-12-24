# Behavior specification

## Evidence from the original

Reference: PcWinTech **1.1.2**. These sources document the interface; they do not establish how the executable behaves in every state. No runtime comparison has been completed yet.

- The [publisher's screenshot](https://www.pcwintech.com/files/simpleshutdowntimer.png) shows three time fields, **Start**, and an action list in this order: Logoff, Reboot, Shutdown, Hibernate, Sleep. Shutdown is selected in the image.
- The [publisher's description](https://www.pcwintech.com/simple-shutdown-timer) describes stopping a countdown and two command-line forms: `SimpleShutdownTimer.exe 02:30:00` starts a two-hour, thirty-minute countdown; `SimpleShutdownTimer.exe /sleepnow` requests immediate standby without a countdown or icon. These are reference examples, not instructions to run on a working PC.

## Requirements for this project

These are acceptance criteria, not claims about the old executable.

| ID | Expected behavior |
| --- | --- |
| UI-1 | Show all three fields, the action list and Start in one compact dialog. Offer the five actions above, with Shutdown as the default. |
| UI-2 | Start a valid countdown in place. Show time remaining and make Stop available without opening another window. |
| UI-3 | Minimize and restore without losing time, changing the selected action or starting a second countdown. Stop must still work after restoring. |
| TIME-1 | Reject invalid or overflowing durations without arming a timer. A zero-duration form submission must not trigger an immediate power action. |
| TIME-2 | A change to the wall clock or time zone must not change the duration. Never fire early or issue the action twice. |
| STOP-1 | Once Stop succeeds, that countdown can never issue an action, even after restart of the timer, a delayed callback or resume from sleep. |
| OS-1 | Only request the selected action. If Windows rejects it, report the failure without silently substituting another action, retrying or forcing applications closed. |
| CLI-1 | Support the two documented command-line forms. Reject malformed arguments without starting a countdown or requesting a power action. |

**Cancellation boundary:** Stop can cancel a pending countdown. Once the timer has committed to the OS request, it must not report a successful cancellation. An accepted request is not proof that Windows completed the transition.

## Questions for the reference run (M0)

| Case | What to record |
| --- | --- |
| Minimize and restore | Check idle and running states separately. Which control or gesture minimizes it? Where does it go: taskbar, notification area or elsewhere? How is it restored? |
| Close | Compare the title-bar close button and Alt+F4 while idle and running. Does the timer exit, hide or keep counting? |
| Input | Try empty fields, paste, zero, 59/60, large hours and non-numeric text. Record rejection, normalization and limits. |
| Stop and restart | Note field values, focus, selected action and button labels before and after Stop. Check whether a second launch affects the first. |
| Sleep and resume | Resume before and after the original deadline. Does suspended time count? Is there an immediate action on wake? |
| Keyboard and CLI | Record tab order, Enter/Escape, shortcuts, command-line defaults and invalid arguments. |

Use the [reference protocol](testing.md#reference-protocol) and add results here. For each case record **observed**, **chosen behavior** and **reason for any difference**. Do not infer a tray icon, close behavior or resume policy from the screenshot.
