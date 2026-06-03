// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "DosipasCodec",
    platforms: [
        .iOS(.v13),
        .macOS(.v11),
    ],
    products: [
        .library(name: "DosipasCodec", targets: ["DosipasCodec"]),
    ],
    targets: [
        // asn1c-generated UPER codec. All headers are public to dependants
        // within the package; consumers see only the Swift surface.
        .target(
            name: "DosipasGenerated",
            path: "generated",
            publicHeadersPath: ".",
            cSettings: [
                .unsafeFlags([
                    "-Wno-unused-parameter",
                    "-Wno-unreachable-code",
                    "-Wno-cast-align",
                    "-Wno-uninitialized-const-pointer",
                ]),
            ]
        ),
        // Public C bridge — depends on the generated codec for its types,
        // exposes only `uic-bridge.h` through `bridge/include/`.
        .target(
            name: "CDosipasBridge",
            dependencies: ["DosipasGenerated"],
            path: "bridge",
            exclude: ["uic-bridge.h"],
            publicHeadersPath: "include",
            cSettings: [
                .unsafeFlags([
                    "-Wno-unused-parameter",
                    "-Wno-unreachable-code",
                ]),
            ]
        ),
        // Swift wrapper — the public product.
        .target(
            name: "DosipasCodec",
            dependencies: ["CDosipasBridge"],
            path: "ios",
            exclude: ["Tests", "module.modulemap"],
            resources: [
                .copy("PrivacyInfo.xcprivacy"),
            ]
        ),
        .testTarget(
            name: "DosipasCodecTests",
            dependencies: ["DosipasCodec"],
            path: "ios/Tests",
            resources: [
                .copy("Fixtures"),
            ]
        ),
    ]
)
