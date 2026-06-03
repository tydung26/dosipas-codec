import Foundation

/// UIC IRS 90918-9 conformant DOSIPAS Level-2 frame builder.
///
/// Single-statement call site in `TicketSigningModule`: `prepare(...)` returns
/// `level2DataToSign`; caller signs that with `KeychainSigner`; `finalize(sig)`
/// returns the wire bytes.
///
/// All wire-format work is delegated to `uic-bridge.{c,h}` (asn1c-generated
/// codec, common with Android). This file only marshals Swift types to the
/// stateless C surface; it never touches the codec structs directly.
final class UicL2FrameBuilder {
    let level2DataToSign: Data
    private let staticBytes: Data
    private let signerInfo: SignerMetadata
    private let day: Int32
    private let secondOfDay: Int32

    private init(
        staticBytes: Data,
        signerInfo: SignerMetadata,
        day: Int32,
        secondOfDay: Int32,
        level2DataToSign: Data
    ) {
        self.staticBytes = staticBytes
        self.signerInfo = signerInfo
        self.day = day
        self.secondOfDay = secondOfDay
        self.level2DataToSign = level2DataToSign
    }

    /// Decodes the caller-supplied U2 envelope, attaches a fresh FDC1 inner
    /// payload (timestamp + app-id), and returns the UPER-encoded
    /// `Level2DataType` bytes the signer must sign.
    static func prepare(
        staticBytes: Data,
        signerInfo: SignerMetadata,
        date: Date = Date()
    ) throws -> UicL2FrameBuilder {
        guard !staticBytes.isEmpty else {
            throw TicketSigningError.signFailed("empty static frame")
        }
        let (day, secondOfDay) = utcDayAndSecond(of: date)
        let level2DataToSign = try callBridge { staticPtr, staticLen, outBuf, outLen in
            signerInfo.appIdCString.withCString { appIdPtr in
                uic_bridge_build_level2_to_sign(
                    staticPtr, staticLen, appIdPtr, day, secondOfDay, outBuf, outLen)
            }
        } onBytes: { staticBytes }

        return UicL2FrameBuilder(
            staticBytes: staticBytes,
            signerInfo: signerInfo,
            day: Int32(day),
            secondOfDay: Int32(secondOfDay),
            level2DataToSign: level2DataToSign
        )
    }

    /// Embeds the device signature into the L2 slot and returns the final
    /// wire bytes.
    func finalize(signature: Data) throws -> Data {
        guard !signature.isEmpty else {
            throw TicketSigningError.signFailed("empty signature")
        }
        return try callBridge { staticPtr, staticLen, outBuf, outLen in
            signerInfo.appIdCString.withCString { appIdPtr in
                signature.withUnsafeBytes { sigRaw in
                    let sigPtr = sigRaw.bindMemory(to: UInt8.self).baseAddress
                    return uic_bridge_assemble_final_frame(
                        staticPtr, staticLen,
                        appIdPtr,
                        Int(day), Int(secondOfDay),
                        sigPtr, signature.count,
                        outBuf, outLen)
                }
            }
        } onBytes: { staticBytes }
    }
}

// MARK: - Helpers

private extension SignerMetadata {
    /// FDC1 `appId` placeholder used by the current wrapper. v1.0.0 exposes
    /// this as a parameter on `prepare(...)` so consumers supply their own
    /// 4-character IA5 value.
    var appIdCString: String { "DOSI" }
}

private func utcDayAndSecond(of date: Date) -> (Int, Int) {
    var cal = Calendar(identifier: .gregorian)
    cal.timeZone = TimeZone(identifier: "UTC")!
    // `DateComponents.dayOfYear` is iOS 18+; `ordinality(of:.day, in:.year)`
    // is the iOS 8+ equivalent and matches Kotlin `Calendar.DAY_OF_YEAR`
    // (1..366) byte-for-byte.
    let day = cal.ordinality(of: .day, in: .year, for: date) ?? 1
    let components = cal.dateComponents([.hour, .minute, .second], from: date)
    let secondOfDay =
        ((components.hour ?? 0) * 3600) +
        ((components.minute ?? 0) * 60) +
        (components.second ?? 0)
    return (day, secondOfDay)
}

/// Wraps the C bridge's `outBytes`/`outLen` calling convention into a Swift
/// `Data` + maps non-OK statuses to `TicketSigningError`.
private func callBridge(
    _ invoke: (UnsafePointer<UInt8>?, Int, UnsafeMutablePointer<UnsafeMutablePointer<UInt8>?>, UnsafeMutablePointer<Int>) -> uic_bridge_status,
    onBytes: () -> Data
) throws -> Data {
    let staticBytes = onBytes()
    var outPtr: UnsafeMutablePointer<UInt8>? = nil
    var outLen: Int = 0

    let status = staticBytes.withUnsafeBytes { raw -> uic_bridge_status in
        let basePtr = raw.bindMemory(to: UInt8.self).baseAddress
        return invoke(basePtr, staticBytes.count, &outPtr, &outLen)
    }

    guard status == UIC_BRIDGE_OK else {
        throw TicketSigningError.signFailed("uic_bridge status=\(status.rawValue)")
    }
    guard let outPtr = outPtr else {
        throw TicketSigningError.signFailed("uic_bridge returned OK with null pointer")
    }
    let result = Data(bytes: outPtr, count: outLen)
    free(outPtr)
    return result
}
