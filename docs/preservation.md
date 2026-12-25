# Preserving 48 KiB of simplicity

*What should a Windows shutdown timer do with the second click of a double-click?*

We thought the hard part would be turning a computer off at the right moment. Then we watched our own program do something worse: it stopped exactly as instructed, and immediately started again.

## A download, a bedtime, a change of plans

Shane Croft describes the point of [PcWinTech's Simple Shutdown Timer](https://www.pcwintech.com/simple-shutdown-timer) with a familiar problem. The computer still has work to do, but you want to go to bed. Give it another 45 minutes. If you come back and find the download crawling along, you need a way to change your mind.

The [portable archive we studied](specification.md#reference-identification) lists a 49,152-byte executable dated July 2009. That's 48 KiB for the EXE, not the size of the whole package or its runtime. The [published screenshot](https://www.pcwintech.com/files/simpleshutdowntimer.png) tells much of the story in a single row: hours, minutes, seconds, Start. The action list sits below the button. Shutdown is already selected.

Our first design test was simple: could someone who remembered that window still enter `45` in Minutes and press Start without learning anything new? We kept the three fields, the order of the five actions and a single main button. We left out accounts, profiles, presets and a background service. We wanted to preserve the small number of decisions, not compete on file size.

## What the evidence lets us say

Our unit of comparison is a **user action and its observable result**. We wrote an independent C++20 program with a native Win32 dialog. We did not recover the original source code.

The [publisher's description](https://www.pcwintech.com/simple-shutdown-timer) tells us how to start and stop a countdown. The screenshot tells us where to put the button. Neither tells us what happens if someone clicks the little cross in the title bar.

Our first attempt to open the original was blocked. We also have partial observations from a standard account in a separate, modified disposable Windows guest. We do not recommend repeating that setup. These notes are evidence about particular interactions, not a safety assessment. The [comparison](specification.md#reference-comparison-m0) separates those observations from the decisions we made where the evidence ran out.

## The window disappeared. Did the timer stop?

In one earlier observation of the original, the timer showed two minutes and 28 seconds. A close message hid the window. Ninety seconds later the timer showed **58 seconds**. The arithmetic was unremarkable. The missing window mattered.

Starting the original again without arguments did not bring the hidden window back. We cannot say which tray gesture would have done it: the tool had shown the window directly. Our own earlier development build (`15b5305`) went to the other extreme. Close ended the process, and launching twice could give you two independent timers.

The candidate keeps the countdown going after Close, but only hides the window if it can put an icon in the notification area. Otherwise a running timer stays on the taskbar. Click the icon or open the app again and you get the same timer back. If Explorer restarts, the window comes back into view. To cancel and quit, press **Ctrl+Q** in the dialog.

Stop raised a smaller question. Suppose you set a minute and a half and change your mind one second later. The original left `1:29` in the fields. Our old build put `1:30` back. We chose the remaining time for the candidate. You can pick up where you left off without doing the subtraction yourself.

## Two clicks, two different commands

A timer has a straightforward cancellation rule: after Stop, an old timer event must never dispatch a power action. Our first implementation already passed that test. Each run has an identity. Stop clears the pending operation. An event carrying an old identity cannot expire a newer run.

A reviewer asked us to look one layer higher. The button occupies the same place before and after a click. Windows can send the second press of a double-click to that very same control, even though its label has changed.

We linked the real dialog to a recorder instead of the power adapter. With a five-second duration and a clock held still, we delivered a press and release on Stop, then the Windows double-click message and another release. The first click cancelled run A. **The second created run B.** No stale event was involved. Every test of run A's cancellation could pass while a user was looking at a newly armed shutdown.

The fix is deliberately asymmetric. If the second click arrives after Stop, the idle button ignores it. If it arrives just after Start, it can still stop the countdown. A blanket delay on both clicks would take away the fastest way to correct a mistake. We also cancel a pending button press when expiry commits to a system request.

The recorder exposed a second trap. We supplied the clipboard text through a test function so we could repeat the same input without touching the desktop clipboard. Select an existing `5`, paste two lines of text into Seconds, and press Start. The old dialog rejected the paste with a beep but kept the valid five. Start quietly used it. Now the dialog explains the rejection and requires an edit in that field before it can start. Both cases are in the native regression suite (`tests/dialog_tests.cpp`).

## How to test a program that turns off its test machine

Most of the work happens without waiting for a real clock. We advance simulated time to one millisecond before a deadline, to the deadline itself and then beyond it. We deliver duplicate notifications and old notifications after a restart. The only output is a list of requested actions. A list of length two where we expect one is a failure, even if a real machine would have disappeared before we could notice.

The following measurements concern earlier development builds, not the current candidate. The first desktop build used `QueryUnbiasedInterruptTime`, which samples at the last system clock tick. The revised build reads Windows' [precise awake-time clock](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-queryunbiasedinterrupttimeprecise). A timer notification is a chance to check the deadline, not proof that another second elapsed. We round the starting instant up and subsequent readings down to whole milliseconds. Converting clock units should never make the countdown shorter.

For live power tests we moved the observer outside disposable, offline Windows guests. We tested reboot and hibernation with the first build and shutdown with the first two builds. A successful Windows API return tells us only that a request was accepted. A guest reset followed by another boot tells us the machine actually restarted. For hibernation, we left a distinctively titled window open. The hypervisor reported suspension to disk and that same window returned after resuming. That is stronger evidence than seeing a black screen. It still says nothing about standby on a physical laptop.

We then reversed the experiment. Instead of asking the timer to hibernate Windows, we asked Windows to hibernate while the timer was counting down. We left the guest off longer than the entire 75-second countdown. The same timer showed 70 seconds just before hibernation and 70 on return. It counted down to 64, then Stop restored 75 under the old rule.

The surprise came after the test looked finished. Our observer asked the window to close. The window disappeared, but the process was still there five seconds later. Back then, Close was supposed to quit. We reproduced the problem without hibernating. Windows could deliver the close request while the program was waiting for a message, then leave it waiting. The fix explicitly told the message loop to quit on exit. On the repeat run we checked the process handle, not just the empty desktop.

In a Windows 10 guest, an unsaved Notepad document blocked a shutdown requested by the first build. Choosing Cancel in Windows brought the test text back intact. That experiment illustrates where our responsibility changes. Before the deadline, Stop belongs to the timer. After dispatch, the cancellation we observed belonged to Windows. A timer should never claim to have withdrawn a request it no longer controls.

## The last fraction of a second

An independent review found a case that a stopwatch would almost certainly miss. Start just after a millisecond boundary. We round the start up, so the timer can never fire early. Press Stop within the same millisecond and we round the observation down. One extra millisecond becomes a whole extra second when displayed. At the maximum duration we could even return an hour field the user could not enter.

The regression failed on the old code. We kept the conservative deadline and capped the displayed remainder at the original duration. A timer can give back the time you have left, but it should not invent more.

On the [MSVC candidate](validation.md#msvc-candidate-100) we also tried to get back to a running timer through the notification area. Clicking coordinates from a shell API failed. Opening the overflow and finding the icon by its tooltip worked on both Windows desktops. A second launch recovered the same owner even while its menu was open. A [separate hardware test](validation.md#physical-standby-and-hibernation) showed why the choice of clock matters. We started a 45-second timer and put a Windows 11 desktop into hibernation. When we checked again, 72.6 seconds had passed, but Windows had been awake for only 5.9 of them. The timer still showed 40 seconds. We could watch it count down and press Stop. That result covers this desktop, not every laptop or sleep mode.

Our standard for preservation is that someone can still change their mind about going to bed. A second click should not get the last word.
