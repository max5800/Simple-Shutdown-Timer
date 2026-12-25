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

## Updating or rolling back

Download to a separate folder from a trusted release. Compare `(Get-FileHash .\SimpleShutdownTimer.exe -Algorithm SHA256).Hash` with the trusted release checksum. A matching checksum alone does not authenticate the publisher. Never bypass Windows protection. Stop any pending countdown and close all instances before replacing the EXE. Keep the previous verified version separately. To roll back, stop and close again, verify the old copy against its own trusted checksum and restore it. Do not start either copy with timer arguments during the switch.
