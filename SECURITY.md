# Security policy

## Supported versions

| Version | Supported |
|---------|-----------|
| 1.0.x   | Yes (current) |
| < 1.0.0 | No release exists |

The latest minor of the 1.x line receives security fixes on a best-effort
basis. Older 1.x minors are not patched.

## Reporting a vulnerability

**Do not open a public GitHub issue for security reports.**

Please use GitHub's **private vulnerability reporting** feature on this
repository:

1. Go to <https://github.com/tydung26/dosipas-codec/security/advisories>
2. Click **Report a vulnerability**.
3. Provide a clear description, reproduction steps, and (if known) a
   suggested fix or mitigation.

If private vulnerability reporting is unavailable, contact the maintainer
at **`tydung26@users.noreply.github.com`** with the subject line
`[SECURITY] dosipas-codec`.

> _Note: this contact address is GitHub-routed during project bootstrap.
> A direct address may be substituted in a future revision of this file._

### Response expectations

- Acknowledgement: best-effort, target within 7 days. No SLA.
- Triage & fix: best-effort, target within 30 days for High / Critical.
- Coordinated disclosure: the maintainer will work with the reporter on
  an embargo timeline before public advisory + patch release.

There is **no bug bounty**. Credit is offered in the advisory unless the
reporter prefers anonymity.

## Threat model (summary)

dosipas-codec is a **pure-compute UPER codec**. It does not:

- handle key material or perform cryptographic signing,
- open network sockets,
- read or write persistent storage,
- accept untrusted input from the network (it is invoked synchronously by
  the consumer application with bytes the consumer already controls).

The realistic attack surface is therefore:

- **Decoder soundness on hostile input** — the consumer may feed bytes
  from an external source (e.g., a scanned ticket) into the decoder.
  Memory-safety defects in the asn1c-generated decoder are the primary
  risk class.
- **Encoder wire-format defects** — incorrect UPER output could cause
  downstream verification failure, but is not a confidentiality /
  integrity exploit against this library.

Reports concerning supply-chain integrity of the upstream asn1c project
should be filed with asn1c directly:
<https://github.com/vlm/asn1c/security/advisories>

## Upstream advisory tracking

- **asn1c:** subscribe to <https://github.com/vlm/asn1c/security/advisories>.
- **org.uic:barcode:** the Maven reference encoder used by the
  conformance harness; subscribe to upstream releases.

The maintainer monitors these channels on a best-effort basis. Downstream
consumers concerned about a faster signal should pin a specific version
of dosipas-codec and subscribe to both upstream feeds independently.

## GPG / release signing

Release tags (`v1.x.y`) are GPG-signed. The maintainer's public key
fingerprint will be added to this file before the v1.0.0 release. Until
that fingerprint is published, treat any tag claiming to be a release
with appropriate skepticism.
