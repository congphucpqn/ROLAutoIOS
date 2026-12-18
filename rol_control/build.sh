#!/bin/bash
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
SDK="$(xcrun --sdk iphoneos --show-sdk-path 2>/dev/null || ls -d /opt/theos/sdks/iPhoneOS*.sdk | sort -V | tail -n 1)"
echo "Using SDK: $SDK"

rm -rf "$DIR/build/ROLProxy.app" "$DIR/build/ROLControl.app"
mkdir -p "$DIR/build/ROLProxy.app"

# 1. Generate clean shield/proxy App Icons (120x120 & 180x180)
python3 - <<PY
import zlib, struct, math, os

def make_png(path, size):
    rows = []
    cx, cy = size / 2.0, size / 2.0
    for y in range(size):
        row = bytearray([0])
        for x in range(size):
            t = (x + y) / (2.0 * size)
            r = int(15 + 15 * t)
            g = int(23 + 35 * t)
            b = int(42 + 60 * t)
            dx = (x - cx) / (size * 0.40)
            dy = (y - cy) / (size * 0.40)
            d = math.hypot(dx, dy)
            if 0.72 <= d <= 0.92:
                r, g, b = 56, 189, 248
            elif d < 0.72:
                nx, ny = (x - cx) / (size * 0.28), (y - cy) / (size * 0.28)
                # Letter P for Proxy
                in_p = (
                    (-0.48 <= nx <= -0.18 and -0.65 <= ny <= 0.65) or
                    (-0.48 <= nx <= 0.30 and -0.65 <= ny <= -0.35) or
                    (-0.48 <= nx <= 0.30 and -0.05 <= ny <= 0.20) or
                    (0.10 <= nx <= 0.48 and -0.65 <= ny <= 0.20 and math.hypot(nx - 0.10, (ny + 0.22) * 1.05) <= 0.43)
                )
                if in_p:
                    r, g, b = 34, 197, 94
                else:
                    r, g, b = 18, 28, 52
            row.extend([r, g, b, 255])
        rows.append(bytes(row))
    raw = b"".join(rows)
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)

base = os.path.abspath("$DIR/build/ROLProxy.app")
make_png(os.path.join(base, "AppIcon60x60@2x.png"), 120)
make_png(os.path.join(base, "AppIcon60x60@3x.png"), 180)
PY

# 2. Build rol_sysproxy (root daemon)
clang++ -arch arm64 -isysroot "$SDK" -miphoneos-version-min=15.0 \
  -fobjc-arc -O2 -Wall -Wno-deprecated-declarations -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable \
  -framework Foundation -framework SystemConfiguration \
  "$DIR/rol_sysproxy.mm" -o "$DIR/build/rol_sysproxy"

/usr/bin/codesign --force --sign - --entitlements "$DIR/entitlements_daemon.plist" \
  --generate-entitlement-der "$DIR/build/rol_sysproxy"

# 3. Build ROLProxy.app (standalone external GUI app)
clang++ -arch arm64 -isysroot "$SDK" -miphoneos-version-min=15.0 \
  -fobjc-arc -O2 -Wall -Wno-deprecated-declarations \
  -framework UIKit -framework Foundation -framework QuartzCore \
  "$DIR/ROLControlApp.mm" -o "$DIR/build/ROLProxy.app/ROLProxy"

cp "$DIR/Info.plist" "$DIR/build/ROLProxy.app/Info.plist"
/usr/bin/codesign --force --sign - --entitlements "$DIR/entitlements_app.plist" \
  --generate-entitlement-der "$DIR/build/ROLProxy.app/ROLProxy"

echo "✅ Built rol_sysproxy and ROLProxy.app successfully!"
ls -lh "$DIR/build/rol_sysproxy" "$DIR/build/ROLProxy.app/ROLProxy"
