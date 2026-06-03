# Vendored ASN.1 schema — upstream provenance

The schema under `schema/UicDynamicFrame.asn` is **hand-derived**, not
copied. The upstream lib `org.uic:barcode:1.4.20` defines its V2 wire
format via annotated Java classes — there is no `.asn` file in the
upstream repository corresponding to the V2 dynamic-frame format.

## Source

| Item | Value |
|---|---|
| Upstream repo | `UnionInternationalCheminsdeFer/UIC-barcode` |
| Tag | `1.4.20` |
| Commit SHA | `78b79818050e56ce66a8e0b8e6afe3240cda15be` |
| License | Apache-2.0 (`licence.txt` in upstream) |
| Date pulled | 2026-06-02 |

## Mapped files

The five `@Sequence` classes under
`src/main/java/org/uic/barcode/dynamicFrame/v2/` were translated to the
ASN.1 SEQUENCE types in `schema/UicDynamicFrame.asn`:

| Java class | `.asn` SEQUENCE |
|---|---|
| `DynamicFrame.java` | `DynamicFrame` |
| `Level2DataType.java` | `Level2DataType` |
| `Level1DataType.java` | `Level1DataType` |
| `DataType.java` | `DataType` |
| `SequenceOfDataType.java` (extends `Asn1SequenceOf<DataType>`) | `SequenceOfDataType ::= SEQUENCE OF DataType` |

Field order, type, OPTIONAL flags, and INTEGER constraints (`@IntRange`)
are preserved 1:1 from the `@FieldOrder` / `@Asn1Optional` /
`@RestrictedString` / `@IntRange` annotations. The encoding is
PER UNALIGNED (UPER), matching the lib's `UperEncoder.encode(...)`.

## Conformance

The hand-derived schema must produce byte-equal UPER output to the lib's
runtime encoder. CI byte-compare against a Java reference fixture lives
in Phase 07; the host-side `make test-host` proves round-trip only and
is not a conformance oracle.

## Tooling

| Tool | Version |
|---|---|
| `asn1c` | `0.9.28` (Homebrew). Plan called for `>= 0.9.29`; `0.9.28` proven sufficient for the V2 surface. Upgrade if Phase 07 cross-validation reveals encoder bugs. |
| Generated C | Committed under `generated/`. CI does NOT need `asn1c` installed. |

## Regeneration

```sh
make regen        # re-run asn1c on schema/UicDynamicFrame.asn
make test-host    # build + run the host round-trip smoke test
```

Regen should be a developer concern only, triggered when the upstream V2
Java schema changes (rare — `1.4.20` has been stable; the lib already
has a V3 path for future spec revisions).

## NOTICE (Apache-2.0)

This product re-implements the wire format defined by the UIC barcode
project (Apache 2.0). No source code is vendored verbatim; the schema in
`schema/UicDynamicFrame.asn` is a derived work. Attribution per Apache 2.0
§4(c) is in place via this file.
