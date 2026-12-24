# Working on Simple Shutdown Timer

## Required privacy check before publication

This entire project is public. **Do not push, post or upload anything until you have checked the exact material that will become public.** A draft pull request, a temporary branch and a later deletion do not provide privacy.

1. Review every outgoing commit, including intermediate diffs, file names, branch or tag names, messages, trailers and author/committer identities. Use only a public project identity or an approved no-reply address.
2. Apply the same check to issues, pull requests, comments, reviews, links, screenshots, attachments, logs, CI output, build artifacts and releases. Check embedded metadata and visible background details, not just the main text.
3. Keep private conversations, personal data, credentials, internal infrastructure, local paths and machine identifiers out of the project. Use synthetic examples and public sources. Produce sanitized evidence locally, before uploading it.
4. **If anything is private, uncertain or cannot be inspected, stop.** Remove or replace it and recheck the complete outgoing material. Resolve any remaining uncertainty privately. Never post the questionable material to ask whether it is safe.

Automated scans can help, but a clean scan does not replace this review. A check that runs only after a push is too late.

## Development rules

Start with the [vision](docs/vision.md) and [behavior specification](docs/specification.md). Keep repository documentation and review notes in English.

- Preserve the compact native dialog and the number of steps needed to start or stop a countdown. Explain any visible change and include before/after evidence for UI work.
- Keep observations, design choices and unknowns distinct. Reference the evidence for any new compatibility claim. Document deliberate differences, especially safety fixes.
- Keep timekeeping independent of Win32 controls and isolate operating-system actions. See the [architecture](docs/architecture.md) before adding dependencies or changing these boundaries.
- Add a regression test for behavior changes. Use simulated time and a recording action handler in automated tests. Never issue real power or session commands from shared CI or a developer's working desktop.
- Follow the [test plan](docs/testing.md). Report what ran, what passed and what remains unverified. Do not claim desktop or hardware coverage from a build alone.
- Keep changes scoped to the current [milestone](docs/roadmap.md). Do not commit the original binary, its assets, credentials, private machine details or unsanitized test logs.

Use the [build and test commands](README.md#build-and-test). Keep the recording dialog test separate from the real power adapter.
