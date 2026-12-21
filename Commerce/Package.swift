// swift-tools-version: 5.9
import PackageDescription
let package = Package(
    name: "SporeCommerce",
    platforms: [.iOS(.v16), .macOS(.v13)],
    products: [.library(name: "SporeCommerce", targets: ["SporeCommerce"])],
    targets: [
        .target(name: "SporeAccess"),
        .target(name: "SporeCommerce", dependencies: ["SporeAccess"]),
        .testTarget(name: "SporeCommerceTests", dependencies: ["SporeCommerce"])
    ]
)
