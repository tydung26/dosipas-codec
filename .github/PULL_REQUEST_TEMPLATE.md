<!--
Thanks for sending a PR. Please keep it focused — one concern per PR.
-->

## Summary

<!-- One or two sentences: what changes and why. -->

## Change type

- [ ] Bug fix (non-breaking)
- [ ] Wire-format fix (non-breaking — golden fixtures unchanged)
- [ ] New feature (non-breaking)
- [ ] **Breaking change** (requires v2.0 — please discuss in an issue first)
- [ ] Build / packaging / CI
- [ ] Docs only

## Test plan

- [ ] `make test-host` passes locally
- [ ] `make bridge-conformance` passes locally
- [ ] `make conformance` passes locally (byte-equal vs `org.uic:barcode:1.4.20`)
- [ ] New / updated tests are included where behavior changed
- [ ] Mobile build still succeeds on the affected platform(s)

## Conformance

- [ ] Golden fixtures in `conformance/golden/` are **unchanged** by this PR.
- [ ] If golden fixtures DID change, the PR description explains why and includes a comparison against the upstream Java reference for the new fixture(s).

## Checklist

- [ ] `CHANGELOG.md` has an entry under `## [Unreleased]` in the right section.
- [ ] Public Swift / Kotlin / C API surface is unchanged, OR the PR is explicitly flagged as breaking and targets the next major release.
- [ ] No production traffic, customer data, or operational identifiers (real RICS, real issuer codes, real timestamps) are included in tests or fixtures.
- [ ] Commits are signed (encouraged, not required for contributors).
