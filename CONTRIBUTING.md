# Contributing to dosipas-codec

Thanks for taking the time to look at this project. dosipas-codec is a
focused UPER codec for the UIC DOSIPAS L2 frame format. The maintainer
welcomes bug reports, conformance fixes, and platform packaging
improvements. Feature scope is deliberately narrow — see the README
"What it is not" section.

## Maintenance model

- Sole maintainer: [@tydung26](https://github.com/tydung26).
- Best-effort response. No SLA; please be patient on issue triage.
- Backup / business-continuity arrangements are tracked separately by the
  maintainer (see Phase 10 of the project plan if you are a downstream
  consumer worried about bus-factor).

## Reporting bugs

Use the issue templates:

- **Bug** — runtime crash, build failure, or non-wire-format defect.
- **Feature** — additional codec capability you'd like to discuss before
  building. Please open an issue **before** sending a large PR.
- **Wire-format mismatch** — the highest-priority bug class. Use this
  template **only** with the provided sample fixtures or synthetic data.
  **Do not paste production traffic** — pasted bytes can inadvertently
  reveal operational deployment details (issuer codes, RICS, FDC1
  app-ids). Hex-diff the failing bytes against the upstream Java reference
  before opening.

## Pull requests

1. Fork, branch from `main` (`fix/<scope>` or `feat/<scope>`).
2. Make the change. Keep PRs focused — one concern per PR.
3. **Tests:** every behavior change must come with a test. See `host-tests/`
   for C tests and `conformance/` for the Maven harness.
4. **Conformance:** every PR must still pass:
   - `make test-host`
   - `make bridge-conformance`
   - `make conformance`
   CI will reject any PR that breaks byte-equality with the Java reference.
5. **Signed commits encouraged.** The maintainer signs release tags
   (required for publishing). Commit signing is not enforced on
   contributor PRs but is appreciated.
6. **CHANGELOG.md:** add an entry under `## [Unreleased]` in the
   appropriate section (Added / Changed / Deprecated / Removed / Fixed /
   Security).
7. **Apache-2.0 only.** Submitting a contribution means you agree to the
   Apache-2.0 license terms (see `LICENSE` §5).

### Per-file license headers

dosipas-codec **does not** require per-file Apache-2.0 headers. The
license applies to the whole repository via the top-level `LICENSE` file.
This keeps the ~80 asn1c-generated `*.c` / `*.h` files free of noise that
would have to be re-applied after every `make regen`.

## Regenerating asn1c output

`generated/` is committed; CI does **not** regenerate it. Regen is a
developer concern when the upstream schema changes.

```sh
# Requires asn1c 0.9.28+ on PATH.
brew install asn1c          # macOS
make regen
make test-host              # smoke
make conformance            # confirm byte equality with the Java reference
```

If the host-side test diverges, the schema or asn1c version has shifted —
do not commit until the conformance harness is green again.

## Dependencies in conformance harness

The conformance harness resolves `org.uic:barcode:1.4.20` from
[JitPack](https://jitpack.io). That artifact is **not** on Maven Central;
the upstream UIC project has not historically published there. The Maven
build in `conformance/pom.xml` declares the JitPack repository
accordingly.

Implication for CI: the runner needs network access to `jitpack.io`. If
JitPack is unreachable, the conformance gate cannot run; do not skip the
gate, retry.

## Code style

- **C:** C99. Match the asn1c style in `generated/` for the bridge and JNI
  shim. Public bridge headers (`bridge/uic-bridge.h`) carry brief
  documentation comments.
- **Kotlin:** matches the Android module's `editorconfig` (4-space
  indent). Public API in `io.github.tydung26.dosipas` is SemVer-committed
  from v1.0.0; treat any change to it as a breaking change discussion.
- **Swift:** SwiftPM module name `DosipasCodec`. Public API in the same
  SemVer commitment.

## Security

If you believe you have found a security vulnerability, please **do not**
open a public issue. See [`SECURITY.md`](SECURITY.md) for the disclosure
process.
