#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-only
#
# Build the macOS installer (.pkg) for SONFORM Facet from a finished CMake build.
#
# The package installs, for the whole machine:
#   /Applications/SONFORM Facet.app
#   /Library/Audio/Plug-Ins/VST3/SONFORM Facet.vst3
#   /Library/Audio/Plug-Ins/Components/SONFORM Facet.component   (Audio Unit)
#   /Library/Application Support/WTdusk/SONFORM Facet/{LICENSE.md,Source.tar.gz}
#
# Usage:
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
#   cmake --build build --config Release -j
#   ./build-installer-macos.sh
#
# Optional environment variables (all default to unsigned / not notarized):
#   FACET_CODESIGN_IDENTITY   "Developer ID Application: ..."  signs the app and plug-ins
#   FACET_INSTALLER_IDENTITY  "Developer ID Installer: ..."    signs the .pkg
#   FACET_NOTARIZE=1          notarize + staple (needs both identities and the Apple ID below)
#   APPLE_ID / APPLE_TEAM_ID / APPLE_APP_PASSWORD  notarytool credentials
set -euo pipefail

SRC_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SRC_DIR/build"
OUT_DIR="$SRC_DIR/dist"
SIGN_IDENTITY="${FACET_CODESIGN_IDENTITY:-}"
INSTALLER_IDENTITY="${FACET_INSTALLER_IDENTITY:-}"
NOTARIZE="${FACET_NOTARIZE:-0}"

usage() {
    # Print the header comment block, stopping at the first line of code.
    awk 'NR > 1 && /^#/ { sub (/^# ?/, ""); print; next } NR > 1 { exit }' "${BASH_SOURCE[0]}"
    exit "${1:-0}"
}

while [ $# -gt 0 ]; do
    case "$1" in
        --build-dir)          BUILD_DIR="$2"; shift 2 ;;
        --output-dir)         OUT_DIR="$2"; shift 2 ;;
        --sign-identity)      SIGN_IDENTITY="$2"; shift 2 ;;
        --installer-identity) INSTALLER_IDENTITY="$2"; shift 2 ;;
        --notarize)           NOTARIZE=1; shift ;;
        -h|--help)            usage 0 ;;
        *) echo "Unknown option: $1" >&2; usage 1 ;;
    esac
done

die() { echo "error: $*" >&2; exit 1; }
note() { echo "==> $*"; }

[ "$(uname -s)" = "Darwin" ] || die "this script builds the macOS package and only runs on macOS"

ARTEFACTS="$BUILD_DIR/Facet_artefacts/Release"
VST3="$ARTEFACTS/VST3/SONFORM Facet.vst3"
AU="$ARTEFACTS/AU/SONFORM Facet.component"
APP="$ARTEFACTS/Standalone/SONFORM Facet.app"
for bundle in "$VST3" "$AU" "$APP"; do
    [ -d "$bundle" ] || die "missing $bundle - configure with -DCMAKE_BUILD_TYPE=Release and build first"
done

VST3_BIN="$VST3/Contents/MacOS/SONFORM Facet"
AU_BIN="$AU/Contents/MacOS/SONFORM Facet"
APP_BIN="$APP/Contents/MacOS/SONFORM Facet"

read_plist() { /usr/libexec/PlistBuddy -c "Print :$2" "$1" 2>/dev/null || true; }

# moduleinfo.json is not strict JSON (trailing commas), so take the first
# top-level "Version" entry, which is the plug-in version JUCE just wrote.
VERSION="$(sed -n 's/^[[:space:]]*"Version": "\([^"]*\)".*/\1/p' \
    "$VST3/Contents/Resources/moduleinfo.json" | head -n 1)"
[[ "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "unexpected plug-in version '$VERSION'"

for pair in "app:$APP/Contents/Info.plist:CFBundleShortVersionString" \
            "AU:$AU/Contents/Info.plist:CFBundleVersion" \
            "VST3:$VST3/Contents/Info.plist:CFBundleVersion"; do
    IFS=: read -r what plist key <<<"$pair"
    found="$(read_plist "$plist" "$key")"
    [ "$found" = "$VERSION" ] || die "$what Info.plist reports '$found' but the plug-in version is '$VERSION'"
done

APP_ARCHS="$(lipo -archs "$APP_BIN")"
VST3_ARCHS="$(lipo -archs "$VST3_BIN")"
AU_ARCHS="$(lipo -archs "$AU_BIN")"
[ "$APP_ARCHS" = "$VST3_ARCHS" ] && [ "$VST3_ARCHS" = "$AU_ARCHS" ] \
    || die "architectures differ between app ($APP_ARCHS), VST3 ($VST3_ARCHS) and AU ($AU_ARCHS)"
case "$APP_ARCHS" in
    "arm64 x86_64"|"x86_64 arm64") ARCH_LABEL="Universal"; ARCHS_XML="arm64,x86_64" ;;
    "arm64")                       ARCH_LABEL="Apple-Silicon"; ARCHS_XML="arm64" ;;
    "x86_64")                      ARCH_LABEL="Intel"; ARCHS_XML="x86_64" ;;
    *) die "cannot label architecture '$APP_ARCHS'" ;;
esac

WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/facet-pkg.XXXXXX")"
trap 'rm -rf "$WORK_DIR"' EXIT

STAGE="$WORK_DIR/root"
PAYLOAD_VST3="$STAGE/Library/Audio/Plug-Ins/VST3"
PAYLOAD_AU="$STAGE/Library/Audio/Plug-Ins/Components"
PAYLOAD_DOCS="$STAGE/Library/Application Support/WTdusk/SONFORM Facet"
mkdir -p "$STAGE/Applications" "$PAYLOAD_VST3" "$PAYLOAD_AU" "$PAYLOAD_DOCS"

note "staging version $VERSION ($ARCH_LABEL)"
ditto "$APP"  "$STAGE/Applications/SONFORM Facet.app"
ditto "$VST3" "$PAYLOAD_VST3/SONFORM Facet.vst3"
ditto "$AU"   "$PAYLOAD_AU/SONFORM Facet.component"
cp "$SRC_DIR/LICENSE.md" "$PAYLOAD_DOCS/LICENSE.md"

# The GPL family requires the corresponding source next to the binaries, as the
# Windows installer already does.
git -C "$SRC_DIR" archive --format=tar.gz --prefix="SONFORM-Facet-$VERSION/" \
    -o "$PAYLOAD_DOCS/Source.tar.gz" HEAD

# --- Code signing ----------------------------------------------------------
# Ad-hoc signing is not optional: arm64 binaries that are not signed at all are
# killed by the kernel on launch, and Gatekeeper reports a broken bundle.
sign_bundle() {
    local path="$1"
    if [ -n "$SIGN_IDENTITY" ]; then
        codesign --force --timestamp --options runtime --sign "$SIGN_IDENTITY" "$path"
    else
        codesign --force --timestamp=none --sign - "$path"
    fi
}

if [ -n "$SIGN_IDENTITY" ]; then
    note "signing with $SIGN_IDENTITY"
else
    note "no signing identity configured - using ad-hoc signatures"
fi
for bundle in "$STAGE/Applications/SONFORM Facet.app" \
              "$PAYLOAD_VST3/SONFORM Facet.vst3" \
              "$PAYLOAD_AU/SONFORM Facet.component"; do
    sign_bundle "$bundle"
    codesign --verify --strict "$bundle"
done

# Extended attributes would otherwise be stored as ./._* AppleDouble entries
# in the payload; the signatures live inside each bundle, so clearing them is
# safe.
xattr -cr "$STAGE"
for bundle in "$STAGE/Applications/SONFORM Facet.app" \
              "$PAYLOAD_VST3/SONFORM Facet.vst3" \
              "$PAYLOAD_AU/SONFORM Facet.component"; do
    codesign --verify --strict "$bundle"
done

# --- Build the package -----------------------------------------------------
COMPONENT_PKG="$WORK_DIR/SONFORM-Facet-component.pkg"
DISTRIBUTION="$WORK_DIR/distribution.xml"
OUT_NAME="SONFORM-Facet-$VERSION-macOS-$ARCH_LABEL.pkg"

note "building component package"
pkgbuild --root "$STAGE" \
    --identifier com.sonform.facet.pkg \
    --version "$VERSION" \
    --install-location / \
    --ownership recommended \
    "$COMPONENT_PKG"

cat > "$DISTRIBUTION" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>SONFORM Facet</title>
    <organization>com.sonform.facet</organization>
    <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
    <options customize="never" require-scripts="false" hostArchitectures="$ARCHS_XML"/>
    <volume-check>
        <allowed-os-versions>
            <os-version min="11.0"/>
        </allowed-os-versions>
    </volume-check>
    <choices-outline>
        <line choice="default"/>
    </choices-outline>
    <choice id="default" title="SONFORM Facet $VERSION" visible="false">
        <pkg-ref id="com.sonform.facet.pkg"/>
    </choice>
    <pkg-ref id="com.sonform.facet.pkg">SONFORM-Facet-component.pkg</pkg-ref>
    <conclusion>SONFORM Facet $VERSION is installed. Add the plug-in in your DAW and scan for new
plug-ins if it does not show up right away.</conclusion>
</installer-gui-script>
EOF

mkdir -p "$OUT_DIR"
OUT_PKG="$OUT_DIR/$OUT_NAME"
note "building installer $OUT_NAME"
PRODUCTBUILD_ARGS=(--distribution "$DISTRIBUTION" --package-path "$WORK_DIR" --resources "$WORK_DIR")
if [ -n "$INSTALLER_IDENTITY" ]; then
    PRODUCTBUILD_ARGS+=(--sign "$INSTALLER_IDENTITY")
fi
productbuild "${PRODUCTBUILD_ARGS[@]}" "$OUT_PKG"

# --- Notarization ----------------------------------------------------------
if [ "$NOTARIZE" = "1" ]; then
    [ -n "$SIGN_IDENTITY" ] && [ -n "$INSTALLER_IDENTITY" ] \
        || die "notarization needs FACET_CODESIGN_IDENTITY and FACET_INSTALLER_IDENTITY"
    : "${APPLE_ID:?set APPLE_ID for notarization}"
    : "${APPLE_TEAM_ID:?set APPLE_TEAM_ID for notarization}"
    : "${APPLE_APP_PASSWORD:?set APPLE_APP_PASSWORD for notarization}"
    note "submitting to the notary service"
    xcrun notarytool submit "$OUT_PKG" \
        --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" \
        --wait
    xcrun stapler staple "$OUT_PKG"
    xcrun stapler validate "$OUT_PKG"
fi

# --- Result ----------------------------------------------------------------
(
    cd "$OUT_DIR"
    shasum -a 256 "$OUT_NAME" > "$OUT_NAME.sha256"
)
note "wrote $OUT_PKG"
cat "$OUT_PKG.sha256"
