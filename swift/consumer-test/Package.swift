// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "AdhanConsumer",
    platforms: [.macOS(.v10_15)],
    dependencies: [.package(path: "../..")],
    targets: [
        .executableTarget(name: "AdhanConsumer", dependencies: [
            .product(name: "QuranSourceAdhan", package: "adhan"),
        ]),
    ]
)
