#!/usr/bin/env bash
# Compile the editor plugin on macOS and verify both Mach-O architectures.
set -euo pipefail

if [[ ${1:-} == --help || ${1:-} == -h ]]; then
    printf 'Usage: %s <Unreal Engine installation root>\n' "$0"
    exit 0
fi
if [[ $# -ne 1 ]]; then
    printf 'Usage: %s <Unreal Engine installation root>\n' "$0" >&2
    exit 2
fi
if [[ $(uname -s) != Darwin ]]; then
    printf 'Mac validation requires macOS, Xcode, and a compatible Unreal Engine installation.\n' >&2
    exit 2
fi

root=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ue=$(cd "$1" && pwd)
uat="$ue/Engine/Build/BatchFiles/RunUAT.sh"
plugin="$root/AssetDoctorOne/AssetDoctorOne.uplugin"
[[ -f "$uat" && -f "$plugin" ]] || { printf 'RunUAT.sh or the plugin descriptor was not found.\n' >&2; exit 2; }
xcrun --find lipo >/dev/null
out=$(mktemp -d "${TMPDIR:-/tmp}/asset-doctor-mac.XXXXXXXX")
printf 'Build output and log: %s\n' "$out"
if ! bash "$uat" BuildPlugin "-Plugin=$plugin" "-Package=$out/Package" \
    -HostPlatforms=Mac -TargetPlatforms=Mac -Architecture_Mac=arm64+x64 -Rocket \
    2>&1 | tee "$out/build.log"; then
    printf 'Mac BuildPlugin failed; see %s/build.log\n' "$out" >&2
    exit 1
fi

binaries="$out/Package/Binaries/Mac"
[[ -d "$binaries" ]] || { printf 'The Mac Binaries directory is missing.\n' >&2; exit 1; }
find "$binaries" -type f -name 'UnrealEditor-AssetDoctorOne*.dylib' -print0 > "$out/editor-binaries"
[[ -s "$out/editor-binaries" ]] || { printf 'No AssetDoctorOne editor dylib was built.\n' >&2; exit 1; }
while IFS= read -r -d '' dylib; do
    xcrun lipo -verify_arch arm64 x86_64 "$dylib"
    printf 'Verified arm64 and x86_64: %s\n' "$dylib"
done < "$out/editor-binaries"
