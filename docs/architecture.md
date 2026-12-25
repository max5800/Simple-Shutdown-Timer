# Architecture decisions

## C++20 and Win32

Use a native Win32 dialog resource (`.rc`), standard Windows controls and the Windows SDK. Target MSVC with the statically linked C++ runtime for release builds. Ship one portable EXE that uses Windows system DLLs, with no separate redistributable or GUI framework to install. Verify the actual imports and launch it on a clean desktop before claiming portability.

Rust with `windows-rs` could deliver the same interface. Its safe code and Cargo are real advantages. For this small, Windows-only program, most platform work is dialog messages, handles and power APIs. C++ lets us use the SDK and resource tools directly, without maintaining a Rust FFI boundary. The trade-off is that we must manage lifetimes and arithmetic carefully. Use scoped ownership for handles, checked duration conversions, static analysis and sanitizer tests. Revisit the choice if the scope or maintenance costs change.

## Three responsibilities

1. **Dialog and command line** parse user intent. Keep the dialog DPI-aware. Both entry points use the same validation rules for durations. Treat the explicit immediate-sleep command separately from a zero countdown.
2. **Countdown** owns the selected action, a deadline and an identity for each run. It accepts a time source and has no window handles or power-management calls. The scheduler wakes it up; ticks are not elapsed time.
3. **Windows adapter** translates a committed request into the corresponding Windows API call. Report unsupported actions and errors. Tests substitute a recorder that cannot change machine state.

## Why Stop is reliable

Keep the pending action inside the process. Do not queue a timed shutdown with Windows and hope to revoke it later. Serialize Start, Stop and expiry decisions on one event loop.

- **Start:** validate the duration, capture the action and compute a checked deadline using a monotonic time source. Give the run a new identity.
- **Tick:** ignore stale runs. Recompute time remaining from the deadline so a delayed repaint cannot stretch the countdown. Minimize changes only window visibility.
- **Stop:** invalidate the active run before showing success. A pending notification from that run can no longer dispatch anything.
- **Expiry:** for the current run only, commit once before calling the adapter. A duplicate notification or a late Stop cannot issue another request or claim to undo the first one. Return to idle with a visible error if the request fails.

The [reference study](specification.md#questions-for-the-reference-run-m0) will check the original’s suspended-time semantics. The prototype uses `QueryUnbiasedInterruptTimePrecise` on Windows 10 and later so sleep and hibernation are excluded. The clock reports 100-nanosecond units. Round the start up to a millisecond and later samples down so conversion cannot shorten the requested interval. A delayed message can still make dispatch late. This is a conservative choice, not a compatibility claim.
