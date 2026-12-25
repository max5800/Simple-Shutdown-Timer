# First release: v1.0.0

One target, not a series of intermediate releases. Acceptance applies to the [specified behavior](specification.md), not to unverified details of the original. The [build record](validation.md) separates earlier observations from candidate results.

| Work item | Exit criterion | Status in this change |
| --- | --- | --- |
| M0 · #3 | Identify the reference, compare interactions and explain differences and unknowns. | [Bounded comparison](specification.md#reference-comparison-m0) complete; no claim of identical behavior. |
| M1 · #4 | MSVC Debug, analysis, Release, imports and sanitizer checks. License decision. | MIT for this implementation. Check the CI jobs on the reviewed commit. |
| M2 · #5 | Deterministic validation, deadline, Stop, restart and at-most-once dispatch. | Require portable tests and a recording dialog; no live power requests in CI. |
| M3 · #6 | Compact dialog, keyboard, accessibility, recovery and 100–200% scaling. | Close hides, not cancels. Require Stop, explicit exit and safe fallback checks. |
| M4 · #7 | Five actions, both CLI modes, OS failures and unsaved work. | Record live transitions separately from simulated API calls. |
| M5 · #8 | Test the exact x64 EXE on Windows 11 and 10; distinguish hardware gaps. | Require the [matrix](testing.md#desktop-and-hardware-matrix) and independent review. |
| v1.0.0 · #9 | Audited single EXE, SHA-256, usage, credit, screenshots, support limits and release notes. | [Manual release process](release.md); no automatic tag or publication. |

Unintended actions, failed cancellation, duplicate dispatch or an inaccessible running countdown block shipment. Unknown reference details do not override those constraints.
