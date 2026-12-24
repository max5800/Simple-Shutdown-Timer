# Simple Shutdown Timer

A small Windows timer in honor of Shane Croft's [original Simple Shutdown Timer by PcWinTech](https://www.pcwintech.com/simple-shutdown-timer).

Set hours, minutes and seconds. Choose an action. Press **Start**. Minimize the window and get on with your work. If you change your mind, bring it back and press **Stop**.

That's the whole interaction we want to preserve. The target is a single portable Windows executable with native controls, no installer required and no background service.

**Status: design and reference research.** There is no build to download yet. This is an independent reimplementation, not an official update or a distribution of the original program.

## Project guide

- [Vision](docs/vision.md) — what belongs in the window and what stays out.
- [Behavior specification](docs/specification.md) — evidence, requirements and questions for the original.
- [Architecture](docs/architecture.md) — why C++20 and Win32, and how cancellation works.
- [Test plan](docs/testing.md) — from simulated time to real Windows power transitions.
- [Roadmap](docs/roadmap.md) — what must be true before each milestone is complete.

Read [AGENTS.md](AGENTS.md) before contributing with a coding agent. MIT is proposed for this project; no license has been adopted yet.
