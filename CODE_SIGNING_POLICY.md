# Code Signing Policy

## Attribution
Free code signing provided by [SignPath.io](https://signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

## Signing Scope
Production code signing applies exclusively to official release artifacts built from the `ChrisAILabs/fluid-cursor` repository:
- `FluidCursor.exe` (native Windows x64 executable)
- `FluidCursor-Setup-<version>.msi` (WiX 5 per-user Windows installer)

Nightly builds, local developer builds, pull request artifacts, and third-party forks are **never** signed.

## Build & Source Integrity
- All signed release binaries are compiled exclusively on GitHub-hosted `windows-latest` runners via the public workflow [`.github/workflows/build-release.yml`](.github/workflows/build-release.yml).
- Every release build generates a `SHA256SUMS.txt` manifest and a cryptographic GitHub Build Provenance Attestation (`actions/attest-build-provenance`).
- Signing credentials and API tokens are stored strictly in protected GitHub Actions environment secrets and are never exposed in logs or source code.

## Team Roles & Governance
- **Committers & Reviewers:** `ChrisAILabs` organization maintainers review all code changes before merging into `main`.
- **Signing Approvers:** Designated `ChrisAILabs` maintainers with 2FA enabled manually review and approve each signing request in the SignPath dashboard before a signed release is published.

## Privacy Policy
Fluid Cursor is a 100% offline desktop visual overlay. It does not collect, store, or transmit any user data, analytics, or telemetry. Its settings interface binds strictly to `127.0.0.1:8841` on the local machine.
