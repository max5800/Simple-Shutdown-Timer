# Roadmap

**M0 remains open.** A prototype is being tested in parallel; the [provisional choices](specification.md#prototype-choices-pending-comparison) are not a compatibility claim. These are completion criteria, not completed milestones or release dates. Track individual work items in GitHub Issues as each milestone starts.

| Milestone | Done when |
| --- | --- |
| M0 · Reference study | Run the [reference protocol](testing.md#reference-protocol). Document minimize, restore, close, input limits, cancellation, CLI and resume behavior in the [specification](specification.md). Resolve or explicitly flag any differences before implementing the affected behavior. |
| M1 · Foundation | A clean checkout builds with MSVC in Debug and Release. Document build and test commands. CI runs non-disruptive checks. Confirm the project license before accepting code contributions. |
| M2 · Countdown | Input validation, deadline calculation, cancellation, restart and one-shot dispatch pass deterministic tests with no real OS actions. |
| M3 · Native dialog | The compact Win32 layout works with keyboard input and display scaling. Minimize, restore and Stop pass the chosen reference cases using a recording adapter. |
| M4 · Windows integration | Connect the five actions and the two documented CLI forms. Verify failures and real transitions in isolated test environments. |
| M5 · Validation | Compare the candidate with the reference, run the [desktop and hardware matrix](testing.md#desktop-and-hardware-matrix), record gaps and resolve safety failures. |
| v1.0.0 · First release | Publish the verified portable EXE, checksum, usage notes, screenshots of the new application, tested Windows versions and known limitations. Credit the original author and link the evidence. |

A successful build alone does not complete M5. Start with the smallest meaningful comparison: start a countdown, minimize it, restore it, press Stop and wait past the original deadline.
