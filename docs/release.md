# Preparing 1.0.0 (Windows x64)

Use a clean checkout of the reviewed commit and a fresh build directory. In PowerShell 7.2+ with the Visual Studio 2022 x64 developer environment, Windows SDK, CMake 3.21+ and English `dumpbin.exe` on PATH, run from the project root. Stop on any failure.

```powershell
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
./scripts/Package.ps1 -BuildDir build -OutputDir dist
./scripts/Package.ps1 -OutputDir dist -Verify
```

Release uses the static MSVC runtime (`/MT`). Packaging requires a new output directory. It checks the source and copied EXE for x64, version, size (1 MiB review limit), allowed Windows imports, common path/debug markers and the embedded [MIT notice](../LICENSE) (RCDATA 1). MIT covers this project's own work, not PcWinTech's original program or third-party components. `-Verify` rechecks the two files without rebuilding, executing the EXE or rewriting the checksum.

**Manual approval required.** Packaging does not tag or publish. Record the commit, size, hash and [test evidence](testing.md#release-evidence) for these exact bytes. Review the EXE, metadata, checksum, release notes, screenshots and outgoing history under [the privacy rules](../AGENTS.md). Scans cannot replace inspection. Recheck the hash against the approved record after transfer. Stop on any uncertainty, failed safety check or mismatch. Obtain explicit approval for the exact release before tagging or uploading anything. Ship only `SimpleShutdownTimer.exe` and `SHA256SUMS` as binary assets.

## Release decision

1. Compare the final commit with the [candidate record](validation.md#msvc-candidate-100), including the workflow, build flags, SDK and compiler. Review both push and pull-request results, including the damaged-checksum negative control. Resolve any changed bytes with a new record and desktop pass, not by editing the expected hash.
2. Recheck the [milestones](roadmap.md), independent review, open risks and [release notes](release-notes.md). Use only inspected dialog crops, never a desktop capture. Check the original credit, scope of MIT, support limits and exact unsigned status. Do not describe a checksum as a signature.
3. Keep the candidate separate from any release. A merge decision is not permission to tag or publish. After approval of the integrated commit and exact files, create the annotated `v1.0.0` tag on that commit and prepare a draft release with the reviewed notes and two files. Download both into a fresh directory, run `-Verify` there from the trusted checkout and compare the SHA-256 with the approved record again before publication. Verify the public download after publication. If it differs, withdraw it and investigate; never silently replace a version.

The manual **Verify release downloads** workflow runs `-Verify` on a fresh Windows runner. Dispatch it at the approved tag using the two numeric asset IDs from the release. Compare both logged SHA-256 values with the reviewed files. It has read-only access and does not publish or execute the EXE. Check the release ID, tag target and asset names independently before dispatch.

## Updating or rolling back

Download to a separate folder from a trusted release. Compare `(Get-FileHash .\SimpleShutdownTimer.exe -Algorithm SHA256).Hash` with the trusted release checksum. A matching checksum alone does not authenticate the publisher. Never bypass Windows protection. Stop any pending countdown and close all instances before replacing the EXE. Keep the previous verified version separately. To roll back, stop and close again, verify the old copy against its own trusted checksum and restore it. Do not start either copy with timer arguments during the switch.
