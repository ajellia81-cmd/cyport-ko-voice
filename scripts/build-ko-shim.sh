#!/usr/bin/env bash
# Builds the open-source launcher/shim only. No Steam sign-in, package or game.
set -euo pipefail
[[ "$(uname -s)/$(uname -m)" = "Darwin/arm64" ]]
p="$(cd "${1:?Patched CyPort root}" && pwd)"
out="$(cd "${2:?New output directory}" && pwd)"
[[ ! -e "$out/libMacShim.dylib" ]]
sdk="$(xcrun --sdk iphoneos --show-sdk-path)"
swiftc="$(xcrun --sdk iphoneos -f swiftc)"
tc="$(dirname "$(dirname "$swiftc")")"
la="$p/shim/third_party/libarchive"
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
xcrun --sdk iphoneos swiftc -target arm64-apple-ios16.0 -sdk "$sdk" -O -parse-as-library -emit-object \
  -module-name MacShimUI -import-objc-header "$p/shim/Voice.h" -wmo \
  "$p"/shim/{Voice,Launcher,StoresCore,StoresUI,GameCloud,SaveSlotAudit,ModManager,ModManagerMore,ModManagerAudio,ModManagerUI}.swift \
  -o "$tmp/Launcher.o"
xcrun --sdk iphoneos clang -target arm64-apple-ios16.0 -isysroot "$sdk" -dynamiclib -fobjc-arc -O2 \
  "-L$sdk/usr/lib/swift" "-L$tc/lib/swift/iphoneos" -Xlinker -rpath -Xlinker /usr/lib/swift \
  -install_name @rpath/libMacShim.dylib -compatibility_version 9999.0.0 -current_version 9999.0.0 \
  -framework Foundation -framework UIKit -framework GameController -framework QuartzCore \
  -framework Security -framework CoreGraphics -framework CoreFoundation -framework Metal -framework UniformTypeIdentifiers -framework WebKit \
  -lz -lbz2 -liconv -Wl,-load_hidden,"$la/ios/libarchive.a" -Wl,-load_hidden,"$la/ios/liblzma.a" \
  -Wl,-reexport_framework,Foundation -Wl,-reexport_framework,CoreGraphics -Wl,-reexport_framework,Security -Wl,-reexport_framework,Metal \
  "$p"/shim/{MacShim.m,PassMerge.m,MacShimC.c,PadLayout.c,StoreCodecs.c,ModManagerCore.c,third_party/lzma/LzmaDec.c} \
  "$tmp/Launcher.o" -o "$out/libMacShim.dylib"
test "$(xcrun lipo -archs "$out/libMacShim.dylib")" = arm64
xcrun otool -D "$out/libMacShim.dylib" | grep -Fx '@rpath/libMacShim.dylib'
xcrun vtool -show-build "$out/libMacShim.dylib" | grep -E 'platform[[:space:]]+IOS([[:space:]]|$)'
# The repository's unmodified official prebuilt shim exports the same ABI.
# Any removed export would be an installation regression, so fail closed.
LC_ALL=C xcrun nm -gUj "$p/prebuilt/libMacShim.dylib" | grep -vE '^_\$[sS]' | LC_ALL=C sort -u > "$tmp/baseline"
LC_ALL=C xcrun nm -gUj "$out/libMacShim.dylib" | grep -vE '^_\$[sS]' | LC_ALL=C sort -u > "$tmp/patched"
test -s "$tmp/baseline" && test -s "$tmp/patched"
LC_ALL=C comm -23 "$tmp/baseline" "$tmp/patched" > "$tmp/removed"
if [ -s "$tmp/removed" ]; then
  printf 'Shim lost %s upstream exports.\n' "$(wc -l < "$tmp/removed")" >&2
  exit 5
fi
(cd "$out" && shasum -a 256 libMacShim.dylib > libMacShim.sha256)
