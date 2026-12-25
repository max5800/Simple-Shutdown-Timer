# Windows x64 releases

## Semantic Release

[Build and test](../.github/workflows/build.yml) uses the [semantic-release JS API](../scripts/release.mjs) on `main`. Since the last stable `vX.Y.Z` tag, `fix`, `perf` and `refactor` give a patch, `feat` a minor and a breaking change a major. Review the squash title and body: they are release inputs. Documentation, CI and maintenance alone do not release. A `fix: ...` after `v1.0.0` proposes `v1.0.1`. No version commit, npm publication or issue comments are needed.

On pushes to `main` the read-only plan uses the checkout itself for Git probes and prints a preview of the notes. All three Windows jobs build the proposed version. Branches, pull requests, local builds and runs without a release proposal use `0.0.0` unless specified otherwise. The version is shared by the manifest, PE file and product resources, and package checks. No push or pull request uploads the executable or creates a tag. Node 24 (24.10 or later) is needed only for release tooling; run `npm ci --ignore-scripts` and `npm test` to exercise local Git fixtures and a mock GitHub client.

## Review the candidate

Use a clean checkout of the reviewed commit and a fresh build directory. In PowerShell 7.2+ with the Visual Studio 2022 x64 developer environment, Windows SDK, CMake 3.21+ and English `dumpbin.exe` on PATH, run from the project root. Stop on any failure.

```powershell
$version = '1.0.1' # Example only: use the main plan's result.
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64 "-DSST_VERSION=$version"
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
./scripts/Package.ps1 -Version $version -BuildDir build -OutputDir dist
./scripts/Package.ps1 -Version $version -OutputDir dist -Verify
```

Release uses the static MSVC runtime (`/MT`). Packaging requires a new output directory. It checks the source and copied EXE for x64, version, size (1 MiB review limit), allowed Windows imports, common path/debug markers and the embedded [MIT notice](../LICENSE) (RCDATA 1). MIT covers this project's own work, not PcWinTech's original program or third-party components. `-Verify` rechecks the two files without rebuilding, executing the EXE or rewriting the checksum.

**Manual approval required.** Packaging does not tag or publish. Record the commit, size, hash and [test evidence](testing.md#release-evidence) for these exact bytes. Review the EXE, metadata, checksum, release notes, screenshots and outgoing history under [the privacy rules](../AGENTS.md). Scans cannot replace inspection. Recheck the hash against the approved record after transfer. Stop on any uncertainty, failed safety check or mismatch. Obtain explicit approval for the exact release before tagging or uploading anything. Ship only `SimpleShutdownTimer.exe` and `SHA256SUMS` as binary assets.

## Release decision

1. Compare the final commit with the [candidate record](validation.md#msvc-candidate-100), including the workflow, build flags, SDK and compiler. Review both push and pull-request results, including the damaged-checksum negative control. Resolve any changed bytes with a new record and desktop pass, not by editing the expected hash.
2. Recheck the [milestones](roadmap.md), independent review, open risks and [release notes](release-notes.md). Use only inspected dialog crops, never a desktop capture. Check the original credit, scope of MIT, support limits and exact unsigned status. Do not describe a checksum as a signature.
3. Keep the candidate separate from any release. A merge decision is not permission to tag or publish. After approval, select **Actions → Build and test → Run workflow → main**. Supply the reviewed full commit SHA, proposed version without `v` and lowercase EXE SHA-256. This authorizes a **public Git tag** and transfer of the reviewed files, **not publication of the release**. The workflow rebuilds, checks the hash and transfers only the approved pair via a one-day Actions artifact. Treat this artifact as public. Only the draft job has write permission; it waits for the full matrix, rechecks the files, version and branch head, and creates a lightweight tag and a GitHub draft. Do not retry an old run. If a failure leaves a tag or incomplete draft, inspect both before recovery; never move the tag or silently replace a version.
4. Check the draft notes against the reviewed changes. Add the tested systems, limitations, signing status, hash and links to the evidence. Verify both downloaded assets before explicit publication and again afterward. Withdraw and investigate any mismatch. Finish or resolve the draft before starting another release: its tag is already visible to semantic-release.

The manual **Verify release downloads** workflow runs `-Verify` on a fresh Windows runner. Dispatch it at the approved tag using the two numeric asset IDs from the release. Compare both logged SHA-256 values with the reviewed files. It has read-only access and does not publish or execute the EXE. Check the release ID, tag target and asset names independently before dispatch.

## Authenticode (not enabled)

Current builds are unsigned. A Git tag, GitHub artifact and SHA-256 file do not identify a Windows publisher. For future public signing, use a verified service with a protected signing key and explicit approval (for example, [SignPath Foundation](https://signpath.org/terms.html) if accepted). Sign the reviewed MSVC executable with SHA-256 and a trusted RFC 3161 timestamp. Verify the expected publisher, chain and timestamp with `signtool verify /pa /all /v /tw SimpleShutdownTimer.exe`, treating warnings as failures. **Then** package, test, hash and approve the signed bytes. Promote that exact signed artifact without rebuilding or signing it again; the current unsigned rebuild workflow must be adapted before enabling signing. Recheck the downloaded signature. [SmartScreen](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation) can still warn about a new file.

## Updating or rolling back

Download to a separate folder from a trusted release. Compare `(Get-FileHash .\SimpleShutdownTimer.exe -Algorithm SHA256).Hash` with the trusted release checksum. A matching checksum alone does not authenticate the publisher. Never bypass Windows protection. Stop any pending countdown and close all instances before replacing the EXE. Keep the previous verified version separately. To roll back, stop and close again, verify the old copy against its own trusted checksum and restore it. Do not start either copy with timer arguments during the switch.
