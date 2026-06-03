import XCTest
@testable import DosipasCodec

final class UicL2FrameBuilderTests: XCTestCase {

    /// Same deterministic clock + appId the Java fixture generator and the
    /// host-side C tests use. Must stay in lockstep with
    /// `conformance/src/.../FixtureGenerator.java` and
    /// `host-tests/fixture.{c,h}`.
    private static let fixtureAppId = "DOSI"
    private static let fixtureDayOfYear: Int = 153
    private static let fixtureSecondOfDay: Int = 36000
    private static let fixtureSignature = Data("device-l2-sig-der".utf8)

    private static func loadFixture(_ name: String) throws -> Data {
        guard let url = Bundle.module.url(
            forResource: name, withExtension: "bin", subdirectory: "Fixtures"
        ) else {
            throw XCTSkip("Fixture '\(name).bin' missing from test bundle.")
        }
        return try Data(contentsOf: url)
    }

    /// Builds the deterministic reference clock the fixture pins to.
    /// 2026 is a non-leap year; day 153 = 2026-06-02; 36000s = 10:00:00 UTC.
    private static func fixtureDate() -> Date {
        var components = DateComponents()
        components.year = 2026
        components.month = 6
        components.day = 2
        components.hour = 10
        components.minute = 0
        components.second = 0
        components.timeZone = TimeZone(identifier: "UTC")
        return Calendar(identifier: .gregorian).date(from: components)!
    }

    func test_prepare_returnsLevel2DataToSign() throws {
        let staticFrame = try Self.loadFixture("static-frame")
        let builder = try UicL2FrameBuilder.prepare(
            staticBytes: staticFrame,
            appId: Self.fixtureAppId,
            date: Self.fixtureDate()
        )
        XCTAssertFalse(builder.level2DataToSign.isEmpty)
        // Bridge conformance test shows the L2 payload is 67 bytes for this
        // fixture; assert the count so a wire-format regression on the
        // Level2DataType encoding fails fast.
        XCTAssertEqual(builder.level2DataToSign.count, 67)
    }

    func test_finalize_matchesJavaReferenceGolden() throws {
        let staticFrame = try Self.loadFixture("static-frame")
        let goldenFinal = try Self.loadFixture("dynamic-frame")

        let builder = try UicL2FrameBuilder.prepare(
            staticBytes: staticFrame,
            appId: Self.fixtureAppId,
            date: Self.fixtureDate()
        )
        let finalFrame = try builder.finalize(signature: Self.fixtureSignature)

        XCTAssertEqual(
            finalFrame, goldenFinal,
            "Swift bridge output must be byte-equal to the Java reference golden."
        )
    }

    func test_prepare_emptyStaticBytes_throwsInvalidInput() {
        XCTAssertThrowsError(
            try UicL2FrameBuilder.prepare(staticBytes: Data(), appId: "DOSI")
        ) { error in
            guard case DosipasCodecError.invalidInput(let field) = error else {
                return XCTFail("Expected .invalidInput, got \(error)")
            }
            XCTAssertEqual(field, "staticBytes")
        }
    }

    func test_prepare_emptyAppId_throwsInvalidInput() throws {
        let staticFrame = try Self.loadFixture("static-frame")
        XCTAssertThrowsError(
            try UicL2FrameBuilder.prepare(staticBytes: staticFrame, appId: "")
        ) { error in
            guard case DosipasCodecError.invalidInput(let field) = error else {
                return XCTFail("Expected .invalidInput, got \(error)")
            }
            XCTAssertEqual(field, "appId")
        }
    }

    func test_prepare_invalidStaticBytes_throwsDecodeFailed() {
        let garbage = Data(repeating: 0xFF, count: 16)
        XCTAssertThrowsError(
            try UicL2FrameBuilder.prepare(staticBytes: garbage, appId: "DOSI")
        ) { error in
            XCTAssertEqual(error as? DosipasCodecError, .decodeFailed)
        }
    }
}
