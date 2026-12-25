# Application icon

The [publisher's screenshot](https://www.pcwintech.com/files/simpleshutdowntimer.png) shows a small, light clock with a blue rim. The new artwork uses independently drawn circles, hands and ticks. A cyan quarter of the rim suggests a countdown; it is static, not a progress indicator. At 16–24 px only the four main ticks remain, leaving room for the hands.

![Before: generic window symbols. After: the new clock at six sizes on light and dark backgrounds.](icon.png)

Before: version 1.0.0 had no application icon resource and requested the Windows default icon for the tray. The generic windows above are schematic, not Windows artwork. After: the preview shows actual icon frames, not a desktop capture.

[The ICO](../src/timer.ico) contains transparent 32-bit images at 16, 20, 24, 28, 32, 40, 48, 56, 64, 80, 96, 128 and 256 px. It is the executable's only icon group. The dialog sets small and large icons for the caption and taskbar, reloads them on DPI changes and supplies the small icon to the notification area.

To check on Windows, inspect the executable in Explorer, then compare the title bar, minimized taskbar button and notification icon after Close. Restore by clicking the icon. Repeat at 100%, 125%, 150% and 200%, including moving the dialog between monitors. No countdown is needed.
