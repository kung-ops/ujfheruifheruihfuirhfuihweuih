#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mode=$1
case "$mode" in modern) min=15.0; sdk=iphonesimulator; destination='generic/platform=iOS Simulator';; legacy) min=12.0; sdk=iphoneos; destination='generic/platform=iOS';; *) exit 2;; esac
[[ $(uname -s) == Darwin ]] || { echo 'macOS and Xcode required'; exit 1; }
if [[ "$mode" == legacy ]]; then
  [[ $(xcodebuild -version | head -1) == 'Xcode 15.4' ]] || { echo 'Legacy configuration requires Xcode 15.4'; exit 1; }
fi
python3 fixtures/make_exec.py
python3 fixtures/make_runtime.py
xcodegen generate
mkdir -p artifacts
xcodebuild -project NativeEmulatorLab.xcodeproj -scheme NativeEmulatorLab -configuration Release -sdk "$sdk" -destination "$destination" -derivedDataPath "build/$mode" IPHONEOS_DEPLOYMENT_TARGET="$min" CODE_SIGNING_ALLOWED=NO build
app="build/$mode/Build/Products/Release-$sdk/NativeEmulatorLab.app"
test -d "$app"
cmp "$app/standalone.macho" fixtures/standalone.macho
cmp "$app/hello.macho" fixtures/hello.macho
if [[ "$mode" == legacy ]]; then
  test "$(/usr/libexec/PlistBuddy -c 'Print :MinimumOSVersion' "$app/Info.plist")" = 12.0
  lipo -verify_arch arm64 "$app/NativeEmulatorLab"
  xcrun vtool -show-build "$app/NativeEmulatorLab" | tee artifacts/device-build-metadata.txt
  grep -Eq 'minos[[:space:]]+12\.0([[:space:]]|$)' artifacts/device-build-metadata.txt
  grep -Eq 'platform[[:space:]]+IOS([[:space:]]|$)' artifacts/device-build-metadata.txt
  stage=$(mktemp -d)
  trap 'rm -rf "$stage"' EXIT
  mkdir -p "$stage/Payload"
  ditto "$app" "$stage/Payload/NativeEmulatorLab.app"
  archive="$PWD/artifacts/NativeEmulatorLab-unsigned.ipa"
  rm -f "$archive"
  (cd "$stage" && zip -qr "$archive" Payload)
else
  archive="$PWD/artifacts/NativeEmulatorLab-simulator.zip"
  rm -f "$archive"
  (cd "$(dirname "$app")" && zip -qr "$archive" NativeEmulatorLab.app)
fi
