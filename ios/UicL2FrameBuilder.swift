#if SWIFT_PACKAGE
import CDosipasBridge
#endif
import Foundation

/// UIC IRS 90918-9 conformant DOSIPAS Level-2 frame builder.
///
/// Mirrors the Kotlin/JNI shape: build the L2 payload bytes the consumer
/// must sign externally (`prepare`), then embed the externally-produced
/// signature back into the static frame (`finalize`). Bit-equal output to
/// the Android wrapper via the shared C bridge in `bridge/`.
///
/// All wire-format work happens in `uic-bridge.{c,h}`. This struct only
/// marshals Swift types onto the stateless C surface.
public struct UicL2FrameBuilder {

    /// UPER-encoded `Level2DataType` bytes the caller must sign externally
    /// (e.g. via `SecKeyCreateSignature` against a P-256 key). The signature
    /// bytes are then passed to ``finalize(signature:)``.
    public let level2DataToSign: Data

    private let staticBytes: Data
    private let appId: String
    private let day: Int
    private let secondOfDay: Int

    /// Decodes the caller-supplied U2 envelope, attaches a fresh FDC1 inner
    /// payload (timestamp + app-id), and returns a builder carrying the
    /// `level2DataToSign` bytes the signer must sign.
    ///
    /// - Parameters:
    ///   - staticBytes: UPER bytes of a `DynamicFrame` with the L2 slot empty.
    ///   - appId: 4-character IA5 application identifier (FDC1 `appId`).
    ///   - date: Reference clock; used to derive UTC day-of-year + second-of-day.
    ///           Defaults to `Date()`.
    public static func prepare(
        staticBytes: Data,
        appId: String,
        date: Date = Date()
    ) throws -> UicL2FrameBuilder {
        guard !staticBytes.isEmpty else {
            throw DosipasCodecError.invalidInput(field: "staticBytes")
        }
        guard !appId.isEmpty else {
            throw DosipasCodecError.invalidInput(field: "appId")
        }
        let (day, secondOfDay) = Self.utcDayAndSecond(of: date)
        let level2 = try Self.invoke { outPtr, outLen in
            staticBytes.withUnsafeBytes { staticRaw in
                appId.withCString { appIdPtr in
                    let basePtr = staticRaw.bindMemory(to: UInt8.self).baseAddress
                    return uic_bridge_build_level2_to_sign(
                        basePtr, staticBytes.count,
                        appIdPtr,
                        Int(day), Int(secondOfDay),
                        outPtr, outLen)
                }
            }
        }
        return UicL2FrameBuilder(
            level2DataToSign: level2,
            staticBytes: staticBytes,
            appId: appId,
            day: day,
            secondOfDay: secondOfDay
        )
    }

    /// Embeds the externally-produced signature into the L2 slot and returns
    /// the final wire-format frame bytes.
    public func finalize(signature: Data) throws -> Data {
        guard !signature.isEmpty else {
            throw DosipasCodecError.invalidInput(field: "signature")
        }
        return try Self.invoke { outPtr, outLen in
            staticBytes.withUnsafeBytes { staticRaw in
                signature.withUnsafeBytes { sigRaw in
                    appId.withCString { appIdPtr in
                        let staticPtr = staticRaw.bindMemory(to: UInt8.self).baseAddress
                        let sigPtr = sigRaw.bindMemory(to: UInt8.self).baseAddress
                        return uic_bridge_assemble_final_frame(
                            staticPtr, staticBytes.count,
                            appIdPtr,
                            Int(day), Int(secondOfDay),
                            sigPtr, signature.count,
                            outPtr, outLen)
                    }
                }
            }
        }
    }

    // MARK: - Internals

    private init(
        level2DataToSign: Data,
        staticBytes: Data,
        appId: String,
        day: Int,
        secondOfDay: Int
    ) {
        self.level2DataToSign = level2DataToSign
        self.staticBytes = staticBytes
        self.appId = appId
        self.day = day
        self.secondOfDay = secondOfDay
    }

    /// Wraps the C bridge's `(uint8_t **outBytes, size_t *outLen)` calling
    /// convention into a Swift `Data`, mapping non-OK status to ``DosipasCodecError``.
    private static func invoke(
        _ body: (UnsafeMutablePointer<UnsafeMutablePointer<UInt8>?>,
                 UnsafeMutablePointer<Int>) -> uic_bridge_status
    ) throws -> Data {
        var outPtr: UnsafeMutablePointer<UInt8>? = nil
        var outLen: Int = 0
        let status = body(&outPtr, &outLen)
        guard status == UIC_BRIDGE_OK else {
            throw Self.mapStatus(status)
        }
        guard let outPtr else {
            throw DosipasCodecError.nullOutput
        }
        let bytes = Data(bytes: outPtr, count: outLen)
        free(outPtr)
        return bytes
    }

    private static func mapStatus(_ status: uic_bridge_status) -> DosipasCodecError {
        switch status {
        case UIC_BRIDGE_ERR_DECODE:        return .decodeFailed
        case UIC_BRIDGE_ERR_ENCODE:        return .encodeFailed
        case UIC_BRIDGE_ERR_ALLOC:         return .allocFailed
        case UIC_BRIDGE_ERR_BAD_ARGUMENT:  return .badArgument
        default:                           return .unknown(code: Int32(bitPattern: status.rawValue))
        }
    }

    /// UTC day-of-year (1..366) + second-of-day (0..86399). Matches Kotlin's
    /// `Calendar.DAY_OF_YEAR` byte-for-byte; deterministic across platforms.
    private static func utcDayAndSecond(of date: Date) -> (Int, Int) {
        var cal = Calendar(identifier: .gregorian)
        cal.timeZone = TimeZone(identifier: "UTC")!
        let day = cal.ordinality(of: .day, in: .year, for: date) ?? 1
        let components = cal.dateComponents([.hour, .minute, .second], from: date)
        let secondOfDay =
            ((components.hour ?? 0) * 3600) +
            ((components.minute ?? 0) * 60) +
            (components.second ?? 0)
        return (day, secondOfDay)
    }
}
