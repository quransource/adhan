// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "QuranSourceAdhan",
    platforms: [.iOS(.v13), .macOS(.v10_15), .tvOS(.v13), .watchOS(.v6), .visionOS(.v1)],
    products: [.library(name: "QuranSourceAdhan", targets: ["QuranSourceAdhan"])],
    targets: [
        .target(name: "QsaSolarEngine", path: "rust/engine", publicHeadersPath: "include"),
        .target(
            name: "QuranSourceAdhan",
            dependencies: ["QsaSolarEngine"],
            path: "swift/Sources/QuranSourceAdhan"
        ),
        .testTarget(
            name: "QuranSourceAdhanTests",
            dependencies: ["QuranSourceAdhan"],
            path: "swift/Tests/QuranSourceAdhanTests"
        ),
    ]
)
