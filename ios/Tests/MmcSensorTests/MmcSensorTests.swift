import CoreBluetooth
import XCTest
@testable import MmcSensor

final class MmcSensorTests: XCTestCase {
    private func hex(_ string: String) -> Data {
        var data = Data(capacity: string.count / 2)
        var idx = string.startIndex
        while idx < string.endIndex {
            let next = string.index(idx, offsetBy: 2)
            let byte = UInt8(string[idx..<next], radix: 16)!
            data.append(byte)
            idx = next
        }
        return data
    }

    func testMotU202Advertisement() {
        let raw = hex("020106030209181716c4c1000000000001ee0be206000000000364e206a000")
        let reading = MmcSensorDecoder.parseAdvertisement(raw)
        XCTAssertNotNil(reading)
        XCTAssertEqual(reading?.model, .motU202)
        XCTAssertEqual(reading?.modelName, "MOT-U202")
        XCTAssertEqual(reading?.temperatureCenti, 1762)
        XCTAssertNil(reading?.humidityCenti)
        XCTAssertEqual(reading?.batteryPct, 100)
    }

    func testMhoC122Advertisement() {
        let raw = hex("02010604084d4d431116fe95ffff4614112233445566c7001964")
        let decoder = MmcSensorDecoder()
        let reading = decoder.feed(adData: raw)
        XCTAssertNotNil(reading)
        XCTAssertEqual(reading?.model, .mhoC122)
        XCTAssertEqual(reading?.modelName, "MHO-C122")
        XCTAssertEqual(reading?.temperatureCenti, 1990)
        XCTAssertEqual(reading?.humidityCenti, 2500)
        XCTAssertEqual(reading?.batteryPct, 100)
    }

    func testCoreBluetoothServiceDataDictionary() {
        let decoder = MmcSensorDecoder()
        let adv: [String: Any] = [
            CBAdvertisementDataServiceDataKey: [
                CBUUID(string: "95FE"): hex("ffff4614112233445566c9ff582a")
            ]
        ]
        let reading = decoder.feedCoreBluetooth(advertisementData: adv, peripheralId: UUID())
        XCTAssertNotNil(reading)
        XCTAssertEqual(reading?.model, .mhoC122)
        XCTAssertEqual(reading?.temperatureC ?? 0, -5.5, accuracy: 0.001)
        XCTAssertEqual(reading?.humidityPct ?? 0, 88.0, accuracy: 0.001)
        XCTAssertEqual(reading?.batteryPct, 42)
    }

    func testCoreBluetoothCombinedServiceAndManufacturerData() {
        let decoder = MmcSensorDecoder()
        let adv: [String: Any] = [
            CBAdvertisementDataServiceDataKey: [
                CBUUID(string: "180F"): hex("64"),
                CBUUID(string: "95FE"): hex("ffff4614112233445566c9ff582a")
            ],
            CBAdvertisementDataManufacturerDataKey: hex("4c000215")
        ]
        let reading = decoder.feedCoreBluetooth(advertisementData: adv, peripheralId: UUID())
        XCTAssertNotNil(reading)
        XCTAssertEqual(reading?.model, .mhoC122)
        XCTAssertEqual(reading?.temperatureC ?? 0, -5.5, accuracy: 0.001)
        XCTAssertEqual(reading?.humidityPct ?? 0, 88.0, accuracy: 0.001)
        XCTAssertEqual(reading?.batteryPct, 42)
    }

    func testCoreBluetoothMotU202ServiceDataDictionary() {
        let decoder = MmcSensorDecoder()
        let adv: [String: Any] = [
            CBAdvertisementDataServiceDataKey: [
                CBUUID(string: "C1C4"): hex("000000000001ee0be206000000000364e206a000")
            ]
        ]
        let reading = decoder.feedCoreBluetooth(advertisementData: adv, peripheralId: UUID())
        XCTAssertNotNil(reading)
        XCTAssertEqual(reading?.model, .motU202)
        XCTAssertEqual(reading?.modelName, "MOT-U202")
        XCTAssertEqual(reading?.temperatureCenti, 1762)
        XCTAssertNil(reading?.humidityCenti)
        XCTAssertEqual(reading?.batteryPct, 100)
    }

    func testUnrelatedAdvertisementReturnsNil() {
        XCTAssertNil(MmcSensorDecoder.parseAdvertisement(hex("0201060509466f6c6f")))
    }
}
