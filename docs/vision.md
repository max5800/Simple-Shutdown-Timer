# A familiar timer for current Windows desktops

The reference is [PcWinTech's Simple Shutdown Timer](https://www.pcwintech.com/simple-shutdown-timer). Someone who used it years ago should be able to set a timer today without learning a new interface.

## The interaction to protect

Imagine a download that needs another 45 minutes. Enter `45` in **Minutes**, leave **Shutdown** selected and press **Start**. Minimize the timer. If the download takes longer, restore the same window and press **Stop**. There should be no second window to find and no other shutdown job to cancel.

Keep the original arrangement: hours, minutes, seconds and the main button on one row, with the action list beneath the button. Use familiar Windows controls and the system font. Preserve proportions at normal scaling, but let text and controls grow with DPI. A readable button matters more than matching a screenshot pixel for pixel.

Closing the window should put the timer out of the way, not change the plan. That only works if the user can get back to Stop. Keep a running timer on the taskbar if the notification icon cannot be created. Opening the app again should reveal the same timer, never arm a second one in that Windows session.

## Scope

- One portable executable. No required installation, runtime download, network access, service or persistent startup entry. No registry settings or remembered action.
- No account, telemetry, in-app updater, preset gallery, custom theme or settings screen for the basic workflow.
- Native keyboard navigation and a clear way to recover the running timer after minimizing it.
- Preserve useful behavior, not defects. If compatibility conflicts with reliable cancellation or risks silent data loss, choose safety and document the difference in the [specification](specification.md).

For any proposed control, ask: **Which part of setting, checking or stopping a timer becomes easier?** If the answer is unclear, leave it out.
