// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "MmcSensor",
    platforms: [
        .iOS(.v14),
    ],
    products: [
        .library(
            name: "MmcSensor",
            targets: ["MmcSensor"]
        ),
    ],
    targets: [
        .binaryTarget(
            name: "MmcSensorCore",
            path: "MmcSensorCore.xcframework"
        ),
        .target(
            name: "MmcSensor",
            dependencies: ["MmcSensorCore"]
        ),
        .testTarget(
            name: "MmcSensorTests",
            dependencies: ["MmcSensor"]
        ),
    ]
)
