#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KIT_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_TMP="$(mktemp -d)"
trap 'rm -rf "$BUILD_TMP"' EXIT

DEVICE_LIB="$KIT_ROOT/lib/ios/ios-arm64/libzm_sensor.a"
SIM_ARM64_LIB="$KIT_ROOT/lib/ios/ios-arm64-simulator/libzm_sensor.a"
SIM_X64_LIB="$KIT_ROOT/lib/ios/ios-x86_64-simulator/libzm_sensor.a"
HEADER_SRC="$KIT_ROOT/components/zm_sensor/include/zm_sensor.h"

for f in "$DEVICE_LIB" "$SIM_ARM64_LIB" "$SIM_X64_LIB" "$HEADER_SRC"; do
    if [[ ! -f "$f" ]]; then
        echo "Missing required input file: $f" >&2
        exit 1
    fi
done

HEADERS_DIR="$BUILD_TMP/Headers"
mkdir -p "$HEADERS_DIR" "$BUILD_TMP/device" "$BUILD_TMP/sim"

cp "$HEADER_SRC" "$HEADERS_DIR/zm_sensor.h"
cat > "$HEADERS_DIR/module.modulemap" <<'EOF'
module ZmSensorCore {
    header "zm_sensor.h"
    export *
}
EOF

cp "$DEVICE_LIB" "$BUILD_TMP/device/libzm_sensor.a"
ranlib "$BUILD_TMP/device/libzm_sensor.a"

lipo -create "$SIM_ARM64_LIB" "$SIM_X64_LIB" -output "$BUILD_TMP/sim/libzm_sensor.a"
ranlib "$BUILD_TMP/sim/libzm_sensor.a"

OUT_XCF="$KIT_ROOT/ios/ZmSensorCore.xcframework"
rm -rf "$OUT_XCF"

xcodebuild -create-xcframework \
    -library "$BUILD_TMP/device/libzm_sensor.a" -headers "$HEADERS_DIR" \
    -library "$BUILD_TMP/sim/libzm_sensor.a" -headers "$HEADERS_DIR" \
    -output "$OUT_XCF"

echo "Built $OUT_XCF"
