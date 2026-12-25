# Preserving 48 KiB of simplicity

*What should a Windows shutdown timer do with the second click of a double-click?*

We thought the hard part would be turning a computer off at the right moment. Then we watched our own program do something worse: it stopped exactly as instructed, and immediately started again.

## A download, a bedtime, a change of plans

Shane Croft describes the point of [PcWinTech's Simple Shutdown Timer](https://www.pcwintech.com/simple-shutdown-timer) with a familiar problem. The computer still has work to do, but you want to go to bed. Give it another 45 minutes. If you come back and find the download crawling along, you need a way to change your mind.

The [portable archive we studied](specification.md#reference-identification) lists a 49,152-byte executable dated July 2009. That's 48 KiB for the EXE, not the size of the whole package or its runtime. The [published screenshot](https://www.pcwintech.com/files/simpleshutdowntimer.png) tells much of the story in a single row: hours, minutes, seconds, Start. The action list sits below the button. Shutdown is already selected.

Our first design test was simple: could someone who remembered that window still enter `45` in Minutes and press Start without learning anything new? We kept the three fields, the order of the five actions and a single main button. We left out accounts, profiles, presets and a background service. We wanted to preserve the small number of decisions, not compete on file size.

## What the evidence lets us say

Projects such as [f3decomp](https://f3decomp.com/) can compare compiled machine code a function at a time. Our unit of comparison is a **user action and its observable result**. Our implementation is independent C++20 with a native Win32 dialog. We did not recover the original source code.

We identified the exact portable sample by version and SHA-256. Its file metadata points to a 32-bit Visual Basic 6 application. We found `Shell_NotifyIconA` and two menu labels, “Show Window” and “Exit”. That makes a notification-area menu a good hypothesis. It still leaves the important question unanswered: what happened when someone pressed Minimize during a countdown?

There is a good reason that question is still open. In an isolated guest, Defender blocked the original executable at launch. A subsequent file scan using updated definitions flagged the same file. A second scanner did not. We left protection on, kept the executable out of this project and [recorded both results](validation.md#offline-reference-check). We cannot tell from those results whether the file is malicious or the detection is mistaken.

We then compared the download with two archived copies. The ZIP had changed between 2010 and 2013. The timer inside had not. The later package added a companion DLL. That detail matters: text extracted from a public sandbox screenshot mentions that very DLL and registration. A scanner can finish its work even if the program it launched never gets past a startup error. The [archive and sandbox evidence](validation.md#historical-reference-evidence) tells us which bytes survived, not how the timer behaved.

For each feature we separate what the author documented, what we measured and what we chose. Combining those into a compatibility percentage would hide exactly the questions we still need to answer.

| Question | Evidence for the original | What we measured or chose for our version |
| --- | --- | --- |
| Can I start a shutdown without opening a settings panel? | The screenshot shows the time fields, selected Shutdown and Start. | The three fields and button are in one dialog. No extra confirmation is needed to start a valid countdown. |
| Does `02:30:00` start by itself? | The author documents automatic start. | Both test desktops showed a running countdown. Stop restored 2 hours and 30 minutes. |
| Can I come back and stop it? | The author describes cancellation. The exact restore gesture is unknown. | A 75-second countdown continued while minimized. The same dialog showed 72 seconds on return and 75 after Stop. We use the taskbar. |
| What happens when I close it or put the machine to sleep? | No verified runtime observation. | Closing cancels a pending run. A running timer kept 70 seconds across virtual hibernation. Physical sleep and wake remain untested. |
| What if another application has unsaved work? | No verified runtime observation. | In a Windows 10 guest, Notepad blocked shutdown. Cancelling in Windows brought the test text back intact. This is not a guarantee for every editor. |

## Two clicks, two different commands

A timer has a straightforward cancellation rule: after Stop, an old timer event must never dispatch a power action. Our first implementation already passed that test. Each run has an identity. Stop clears the pending operation. An event carrying an old identity cannot expire a newer run.

A reviewer asked us to look one layer higher. The button occupies the same place before and after a click. Windows can send the second press of a double-click to that very same control, even though its label has changed.

We linked the real dialog to a recorder instead of the power adapter. With a five-second duration and a clock held still, we delivered a press and release on Stop, then the Windows double-click message and another release. The first click cancelled run A. **The second created run B.** No stale event was involved. Every test of run A's cancellation could pass while a user was looking at a newly armed shutdown.

The fix is deliberately asymmetric. If the second click arrives after Stop, the idle button ignores it. If it arrives just after Start, it can still stop the countdown. A blanket delay on both clicks would take away the fastest way to correct a mistake. We also cancel a pending button press when expiry commits to a system request.

The recorder exposed a second trap. We supplied the clipboard text through a test function so we could repeat the same input without touching the desktop clipboard. Select an existing `5`, paste two lines of text into Seconds, and press Start. The old dialog rejected the paste with a beep but kept the valid five. Start quietly used it. Now the dialog explains the rejection and requires an edit in that field before it can start. Both cases are in the native regression suite (`tests/dialog_tests.cpp`).

## How to test a program that turns off its test machine

Most of the work happens without waiting for a real clock. We advance simulated time to one millisecond before a deadline, to the deadline itself and then beyond it. We deliver duplicate notifications and old notifications after a restart. The only output is a list of requested actions. A list of length two where we expect one is a failure, even if a real machine would have disappeared before we could notice.

The first desktop build used `QueryUnbiasedInterruptTime`, which samples at the last system clock tick. The revised build reads Windows' [precise awake-time clock](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-queryunbiasedinterrupttimeprecise). A timer notification is a chance to check the deadline, not proof that another second elapsed. We round the starting instant up and subsequent readings down to whole milliseconds. Converting clock units should never make the countdown shorter.

For live power tests we moved the observer outside disposable, offline Windows guests. We tested reboot and hibernation with the first build and shutdown with the first two builds. A successful Windows API return tells us only that a request was accepted. A guest reset followed by another boot tells us the machine actually restarted. For hibernation, we left a distinctively titled window open. The hypervisor reported suspension to disk and that same window returned after resuming. That is stronger evidence than seeing a black screen. It still says nothing about standby on a physical laptop.

We then reversed the experiment. Instead of asking the timer to hibernate Windows, we asked Windows to hibernate while the timer was counting down. We left the guest off longer than the entire 75-second countdown. The same timer showed 70 seconds just before hibernation and 70 on return. It counted down to 64, then Stop restored 75.

The surprise came after the test looked finished. Our observer asked the window to close. The window disappeared, but the process was still there five seconds later. We [reproduced this without hibernating](validation.md#countdown-across-virtual-hibernation). Windows could deliver the close request while the program was waiting for a message, then leave it waiting. We now explicitly tell the message loop to quit. On the repeat run we checked the process handle, not just the empty desktop.

The Notepad experiment illustrates where our responsibility changes. Before the deadline, Stop belongs to the timer. After dispatch, the cancellation we observed belonged to Windows. A timer should never claim to have withdrawn a request it no longer controls.

## What we would like to settle next

Given a cleared reference, the first experiment costs just over a minute: set 75 seconds on both versions, minimize, restore, press Stop and wait past the original deadline. Record where each window went, how it came back, which values remained and whether anything fired. Repeat for closing the window and for launching a second instance. Only then can we distinguish a faithful match from a choice that merely seemed familiar.

The [test record](validation.md) separates builds, measurements and missing evidence. Our standard for preservation is that someone can still change their mind about going to bed. A second click should not get the last word.
