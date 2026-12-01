import CoreBluetooth
import Foundation

/// Lightweight passive CoreBluetooth scanner wrapper for iOS.
/// Add `NSBluetoothAlwaysUsageDescription` to your app's Info.plist before using.
public final class MmcBleScanner: NSObject, CBCentralManagerDelegate {
    private var central: CBCentralManager?
    private let decoder = MmcSensorDecoder()
    private let onReading: (UUID, Int, MmcReading) -> Void
    private var wantScan = false

    public init(onReading: @escaping (UUID, Int, MmcReading) -> Void) {
        self.onReading = onReading
        super.init()
        self.central = CBCentralManager(delegate: self, queue: nil)
    }

    public func start() {
        wantScan = true
        if central?.state == .poweredOn {
            central?.scanForPeripherals(
                withServices: nil,
                options: [CBCentralManagerScanOptionAllowDuplicatesKey: true]
            )
        }
    }

    public func stop() {
        wantScan = false
        central?.stopScan()
    }

    public func centralManagerDidUpdateState(_ central: CBCentralManager) {
        if central.state == .poweredOn, wantScan {
            central.scanForPeripherals(
                withServices: nil,
                options: [CBCentralManagerScanOptionAllowDuplicatesKey: true]
            )
        }
    }

    public func centralManager(
        _ central: CBCentralManager,
        didDiscover peripheral: CBPeripheral,
        advertisementData: [String: Any],
        rssi RSSI: NSNumber
    ) {
        guard let reading = decoder.feedCoreBluetooth(
            advertisementData: advertisementData,
            peripheralId: peripheral.identifier
        ) else {
            return
        }
        onReading(peripheral.identifier, RSSI.intValue, reading)
    }
}
