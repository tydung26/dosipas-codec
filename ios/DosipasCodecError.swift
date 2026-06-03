import Foundation

/// Errors surfaced by `UicL2FrameBuilder.prepare(...)` and `finalize(...)`.
///
/// The cases map 1:1 to the C bridge `uic_bridge_status` values plus a small
/// set of Swift-side input checks. Consumers that want their own error type
/// (e.g. a wrapping application error) should re-map at the call site.
public enum DosipasCodecError: Error, Equatable {

    /// A Swift-side input argument failed validation before the C bridge was
    /// ever called. `field` identifies which parameter was rejected.
    case invalidInput(field: String)

    /// `uic_bridge_*` returned `UIC_BRIDGE_ERR_DECODE` — the supplied static
    /// frame bytes did not decode as a valid UPER `DynamicFrame`.
    case decodeFailed

    /// `uic_bridge_*` returned `UIC_BRIDGE_ERR_ENCODE` — internal asn1c
    /// encoder failure.
    case encodeFailed

    /// `uic_bridge_*` returned `UIC_BRIDGE_ERR_ALLOC` — malloc inside the
    /// bridge or codec.
    case allocFailed

    /// `uic_bridge_*` returned `UIC_BRIDGE_ERR_BAD_ARGUMENT` — null pointer
    /// or out-of-range value reaching the C layer (typically a Swift bug).
    case badArgument

    /// The bridge returned `UIC_BRIDGE_OK` but `*outBytes` was null. Indicates
    /// a C-side post-condition violation.
    case nullOutput

    /// The bridge returned a status code Swift does not recognise. Should be
    /// unreachable; included to keep the C ABI forward-compatible.
    case unknown(code: Int32)
}
