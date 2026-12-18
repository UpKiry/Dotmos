#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
app='Dotmos Location.app'
mkdir -p "$app/Contents/MacOS"
cp mac/Info.plist "$app/Contents/Info.plist"
swiftc -parse-as-library -module-cache-path "${TMPDIR:-/tmp}/dotmos-modules" -O mac/DotmosLocation.swift -o "$app/Contents/MacOS/DotmosLocation"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
"$app/Contents/MacOS/DotmosLocation" --self-test
