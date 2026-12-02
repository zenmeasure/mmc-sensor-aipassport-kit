// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "ZmSensor",
    platforms: [
        .iOS(.v14),
    ],
    products: [
        .library(
            name: "ZmSensor",
            targets: ["ZmSensor"]
        ),
    ],
    targets: [
        .binaryTarget(
            name: "ZmSensorCore",
            path: "ZmSensorCore.xcframework"
        ),
        .target(
            name: "ZmSensor",
            dependencies: ["ZmSensorCore"]
        ),
        .testTarget(
            name: "ZmSensorTests",
            dependencies: ["ZmSensor"]
        ),
    ]
)
