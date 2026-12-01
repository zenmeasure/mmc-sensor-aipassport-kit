import CoreBluetooth
import Foundation
import MmcSensorCore

public enum MmcModel: UInt16, Sendable {
    case unknown = 0
    case motU202 = 1
    case mhoC122 = 2
}

public struct MmcReading: Sendable, Equatable {
    public let model: MmcModel
    public let modelName: String
    public let validMask: UInt32
    public let temperatureCenti: Int16?
    public let humidityCenti: UInt16?
    public let batteryPct: UInt8?
    public let batteryMv: UInt16?

    public var temperatureC: Double? {
        temperatureCenti.map { Double($0) / 100.0 }
    }

    public var humidityPct: Double? {
        humidityCenti.map { Double($0) / 100.0 }
    }
}

public final class MmcSensorDecoder {
    private var ctx = mmc_sensor_decoder_t()

    public init() {
        precondition(
            (mmc_sensor_api_version() >> 16) == (MMC_SENSOR_API_VERSION >> 16),
            "Incompatible mmc_sensor native ABI version"
        )
        mmc_sensor_decoder_init(&ctx)
    }

    public func reset() {
        mmc_sensor_decoder_init(&ctx)
    }

    public func feed(
        adData: Data,
        addr7: Data? = nil,
        nowMs: UInt64 = UInt64(ProcessInfo.processInfo.systemUptime * 1000.0)
    ) -> MmcReading? {
        guard !adData.isEmpty else { return nil }
        if let addr7, addr7.count != 7 {
            return nil
        }

        var raw = mmc_sensor_reading_t()
        let ok: Bool = adData.withUnsafeBytes { adBuf in
            guard let adPtr = adBuf.bindMemory(to: UInt8.self).baseAddress else {
                return false
            }
            if let addr7 {
                return addr7.withUnsafeBytes { addrBuf in
                    let addrPtr = addrBuf.bindMemory(to: UInt8.self).baseAddress
                    return mmc_sensor_decoder_feed(&ctx, addrPtr, adPtr, adData.count, nowMs, &raw)
                }
            }
            return mmc_sensor_decoder_feed(&ctx, nil, adPtr, adData.count, nowMs, &raw)
        }
        return ok ? Self.toReading(raw) : nil
    }

    /// Reconstruct standard BLE AD TLV structures from CoreBluetooth's `advertisementData` dictionary
    /// (since iOS does not expose raw advertising bytes directly) and feed them as a single
    /// contiguous AD buffer to the decoder.
    public func feedCoreBluetooth(
        advertisementData: [String: Any],
        peripheralId: UUID? = nil,
        nowMs: UInt64 = UInt64(ProcessInfo.processInfo.systemUptime * 1000.0)
    ) -> MmcReading? {
        let addr7 = peripheralId.map { Self.uuidToPseudoAddr7($0) }
        var combinedAD = Data()

        if let serviceData = Self.extractServiceData(from: advertisementData) {
            for (uuid16, payload) in serviceData {
                if let ad = Self.buildServiceDataAD(uuid16: uuid16, payload: payload) {
                    combinedAD.append(ad)
                }
            }
        }

        if let mfgData = advertisementData[CBAdvertisementDataManufacturerDataKey] as? Data,
           let ad = Self.buildADEntry(type: 0xFF, payload: mfgData) {
            combinedAD.append(ad)
        }

        guard !combinedAD.isEmpty else {
            return nil
        }

        return feed(adData: combinedAD, addr7: addr7, nowMs: nowMs)
    }

    public static func parseAdvertisement(_ adData: Data) -> MmcReading? {
        guard !adData.isEmpty else { return nil }
        var raw = mmc_sensor_reading_t()
        let ok = adData.withUnsafeBytes { buf in
            guard let ptr = buf.bindMemory(to: UInt8.self).baseAddress else { return false }
            return mmc_sensor_parse_adv(ptr, adData.count, &raw)
        }
        return ok ? toReading(raw) : nil
    }

    public static func buildServiceDataAD(uuid16: UInt16, payload: Data) -> Data? {
        var combined = Data([UInt8(uuid16 & 0xFF), UInt8((uuid16 >> 8) & 0xFF)])
        combined.append(payload)
        return buildADEntry(type: 0x16, payload: combined)
    }

    private static func buildADEntry(type: UInt8, payload: Data) -> Data? {
        let length = 1 + payload.count
        guard length <= 255 else { return nil }
        var data = Data([UInt8(length), type])
        data.append(payload)
        return data
    }

    private static func uuidToPseudoAddr7(_ uuid: UUID) -> Data {
        var u = uuid.uuid
        return withUnsafeBytes(of: &u) { raw in
            var bytes = Data([0x01])
            bytes.append(contentsOf: raw.prefix(6))
            return bytes
        }
    }

    private static func extractServiceData(from advertisementData: [String: Any]) -> [(UInt16, Data)]? {
        guard let rawDict = advertisementData[CBAdvertisementDataServiceDataKey] as? [AnyHashable: Data] else {
            return nil
        }
        var out: [(UInt16, Data)] = []
        for (key, value) in rawDict {
            let keyStr = (key as? CBUUID)?.uuidString ?? String(describing: key)
            if let uuid16 = parseUUID16(keyStr) {
                out.append((uuid16, value))
            }
        }
        return out.isEmpty ? nil : out
    }

    static func parseUUID16(_ raw: String) -> UInt16? {
        let trimmed = raw.trimmingCharacters(in: .whitespacesAndNewlines).uppercased()
        if trimmed.count == 4 {
            return UInt16(trimmed, radix: 16)
        }
        let suffix = "-0000-1000-8000-00805F9B34FB"
        if trimmed.count == 36, trimmed.hasPrefix("0000"), trimmed.hasSuffix(suffix) {
            let start = trimmed.index(trimmed.startIndex, offsetBy: 4)
            let end = trimmed.index(trimmed.startIndex, offsetBy: 8)
            return UInt16(trimmed[start..<end], radix: 16)
        }
        return nil
    }

    private static func toReading(_ raw: mmc_sensor_reading_t) -> MmcReading {
        let mask = raw.valid_mask
        let model = MmcModel(rawValue: raw.model) ?? .unknown
        let namePtr = mmc_sensor_model_name(raw.model)
        let name = namePtr.map { String(cString: $0) } ?? "UNKNOWN"
        return MmcReading(
            model: model,
            modelName: name,
            validMask: mask,
            temperatureCenti: (mask & UInt32(MMC_SENSOR_HAS_TEMPERATURE)) != 0 ? raw.temperature_centi : nil,
            humidityCenti: (mask & UInt32(MMC_SENSOR_HAS_HUMIDITY)) != 0 ? raw.humidity_centi : nil,
            batteryPct: (mask & UInt32(MMC_SENSOR_HAS_BATTERY_PCT)) != 0 ? raw.battery_pct : nil,
            batteryMv: (mask & UInt32(MMC_SENSOR_HAS_BATTERY_MV)) != 0 ? raw.battery_mv : nil
        )
    }
}
