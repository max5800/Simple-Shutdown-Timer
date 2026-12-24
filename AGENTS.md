# Working on Simple Shutdown Timer

Start with the [vision](docs/vision.md) and [behavior specification](docs/specification.md). Keep repository documentation and review notes in English.

- Preserve the compact native dialog and the number of steps needed to start or stop a countdown. Explain any visible change and include before/after evidence for UI work.
- Keep observations, design choices and unknowns distinct. Reference the evidence for any new compatibility claim. Document deliberate differences, especially safety fixes.
- Keep timekeeping independent of Win32 controls and isolate operating-system actions. See the [architecture](docs/architecture.md) before adding dependencies or changing these boundaries.
- Add a regression test for behavior changes. Use simulated time and a recording action handler in automated tests. Never issue real power or session commands from shared CI or a developer's working desktop.
- Follow the [test plan](docs/testing.md). Report what ran, what passed and what remains unverified. Do not claim desktop or hardware coverage from a build alone.
- Keep changes scoped to the current [milestone](docs/roadmap.md). Do not commit the original binary, its assets, credentials, private machine details or unsanitized test logs.

There are no build or test commands at this stage. Document the first working commands alongside the build system.
