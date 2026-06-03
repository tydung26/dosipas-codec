# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- ASN.1 schema (`schema/UicDynamicFrame.asn`) hand-derived from `org.uic:barcode:1.4.20`.
- asn1c-generated C sources (`generated/`) committed; CI does not regenerate.
- C bridge API (`bridge/uic-bridge.{h,c}`) exposing `uic_bridge_build_level2_to_sign` and `uic_bridge_assemble_final_frame`.
- JNI shim for Android (`android/src/main/cpp/uic-jni.c`) with exports under `Java_io_github_tydung26_dosipas_UicL2FrameBuilder_*`.
- Kotlin wrapper (`android/src/main/kotlin/io/github/tydung26/dosipas/UicL2FrameBuilder.kt`).
- Swift wrapper placeholder (`ios/UicL2FrameBuilder.swift`) — full API redesign scheduled for v1.0.0 release.
- Host C round-trip + conformance tests (`host-tests/`).
- Maven-driven conformance harness (`conformance/`) comparing C output byte-equal to the Java reference encoder.
- OSS scaffolding: `LICENSE` (Apache-2.0), `NOTICE`, `CONTRIBUTING.md`, `CODE_OF_CONDUCT.md` (Contributor Covenant 2.1), `SECURITY.md`, `CODEOWNERS`, issue + PR templates, Dependabot config.
- GitHub Actions CI workflow covering host conformance, Android multi-ABI AAR build + JVM unit tests, iOS pod lint + SwiftPM test, and repository-level lint (required OSS files, markdownlint, gitleaks secret scan). All action references pinned to commit SHAs.

## [1.0.0] - YYYY-MM-DD

_Placeholder for v1.0.0 release. README install snippets, Maven coords, Pod
version, and SwiftPM tag must all match this version. SemVer commitment
begins at this release: breaking changes require v2.0._
