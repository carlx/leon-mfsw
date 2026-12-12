#!/bin/sh
# Buduje aplikację "Leon CAN" (symulator na biurku) do build/LeonCAN.app.
# Uruchomienie: ./build.sh && open build/LeonCAN.app
set -e
cd "$(dirname "$0")"
APP=build/LeonCAN.app
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS"
swiftc -O -parse-as-library -target arm64-apple-macos14 LeonCAN.swift -o "$APP/Contents/MacOS/LeonCAN"
cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleExecutable</key><string>LeonCAN</string>
  <key>CFBundleIdentifier</key><string>pl.wawrzecki.leoncan</string>
  <key>CFBundleName</key><string>Leon CAN</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>1.0</string>
  <key>LSMinimumSystemVersion</key><string>14.0</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
codesign -s - --force "$APP" >/dev/null 2>&1
echo "Gotowe: $APP"
