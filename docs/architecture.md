# Architecture decisions

## C++20 and Win32

Use a native Win32 dialog resource (`.rc`), standard Windows controls and the Windows SDK. Target MSVC with the statically linked C++ runtime for release builds. Ship one portable EXE that uses Windows system DLLs, with no separate redistributable or GUI framework to install. Verify the actual imports and launch it on a clean desktop before claiming portability.

Rust with `windows-rs` could deliver the same interface. Its safe code and Cargo are real advantages. For this small, Windows-only program, most platform work is dialog messages, handles and power APIs. C++ lets us use the SDK and resource tools directly, without maintaining a Rust FFI boundary. The trade-off is that we must manage lifetimes and arithmetic carefully. Use scoped ownership for handles, checked duration conversions, static analysis and sanitizer tests. Revisit the choice if the scope or maintenance costs change.

## Three responsibilities

1. **Dialog and command line** parse user intent. Keep the dialog DPI-aware. The CLI requires two digits per field; the dialog also permits one digit or a blank. Both feed the same range checks. Treat the explicit immediate-sleep command separately from a zero countdown.
2. **Countdown** owns the selected action, a deadline and an identity for each run. It accepts a time source and has no window handles or power-management calls. The scheduler wakes it up; ticks are not elapsed time.
3. **Windows adapter** translates a committed request into the corresponding Windows API call. Report unsupported actions and errors. Tests substitute a recorder that cannot change machine state.

## Why Stop is reliable

Keep the pending action inside the process. Do not queue a timed shutdown with Windows and hope to revoke it later. Serialize Start, Stop and expiry decisions on one event loop.

- **Start:** validate the duration, capture the action and compute a checked deadline using a monotonic time source. Give the run a new identity.
- **Tick:** ignore stale runs. Recompute time remaining from the deadline so a delayed repaint cannot stretch the countdown. Minimizing or hiding changes visibility, not the deadline.
- **Stop:** sample the remaining time, round up to whole seconds and invalidate the active run before returning those values to the editor. A pending notification from that run can no longer dispatch anything.
- **Expiry:** for the current run only, commit once before calling the adapter. A duplicate notification or a late Stop cannot issue another request or claim to undo the first one. Clear the fields to zero on return and show any error.

The original's resume policy is unknown. We use [QueryUnbiasedInterruptTimePrecise](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-queryunbiasedinterrupttimeprecise) to exclude sleep and hibernation. Round the starting sample up from 100-nanosecond units to milliseconds and later samples down. Cap the result at the requested duration: an immediate Stop can sample the same fractional millisecond as Start. Conversion cannot shorten a countdown, though a delayed message can still make dispatch late.

## One window per Windows session

After argument validation, a named, session-local auto-reset event arbitrates launches. A registered wait posts a message to the owning window, so activation also reaches the tray menu’s nested message loop. The UI ends that menu before revealing the timer. A later launch can signal **show**, never transmit a command or edit the run. Reject a second valid command even if the owner is idle. If the event cannot be opened or created, schedule nothing.

Close normally changes visibility rather than destroying the dialog. Require both Explorer restart notification registration and successful [notification icon setup](https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shell_notifyiconw) before hiding. Otherwise minimize a running timer or quit when idle. On `TaskbarCreated`, reveal the hidden window rather than assuming the icon survived. Reveal also removes the icon. Explicit exit cancels any pending run, destroys the dialog and posts a quit message so the message loop cannot be left waiting.
