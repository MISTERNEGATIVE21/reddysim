#!/bin/sh
# Build and package prebuilt REDDY SIM release binaries for Linux x86_64.
set -eu

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
VERSION="${1:-$(grep 'version:' "$ROOT/package.blood" | sed -E 's/.*"([^"]+)".*/\1/')}"
ARCH="$(uname -m)"
OS="linux"
STAGE_NAME="reddysim-v${VERSION}-${OS}-${ARCH}"
DIST_DIR="$ROOT/dist"
STAGE_DIR="$DIST_DIR/$STAGE_NAME"

echo "=== Packaging $STAGE_NAME ==="

rm -rf "$STAGE_DIR" "$DIST_DIR/${STAGE_NAME}.tar.gz" "$DIST_DIR/SHA256SUMS"
mkdir -p \
    "$STAGE_DIR/bin" \
    "$STAGE_DIR/share/applications" \
    "$STAGE_DIR/share/icons/hicolor/scalable/apps" \
    "$STAGE_DIR/share/icons/hicolor/256x256/apps" \
    "$STAGE_DIR/share/reddysim/examples"

echo "1/4 Building reddysim (Blood engine)..."
(cd "$ROOT" && blood test && blood build reddysim.main -o ./reddysim)

echo "2/4 Building reddysim-gui (Qt 6 Quick IDE, Release)..."
cmake -S "$ROOT/gui" -B "$ROOT/gui/build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/gui/build" -j

echo "3/4 Staging release tree..."
install -m 0755 "$ROOT/reddysim" "$STAGE_DIR/bin/reddysim"
install -m 0755 "$ROOT/gui/build/reddysim-gui" "$STAGE_DIR/bin/reddysim-gui"
if command -v strip >/dev/null 2>&1; then
    strip --strip-unneeded "$STAGE_DIR/bin/reddysim" "$STAGE_DIR/bin/reddysim-gui" 2>/dev/null || true
fi

install -m 0755 "$ROOT/install.sh" "$STAGE_DIR/install.sh"
install -m 0644 "$ROOT/share/reddysim.desktop" "$STAGE_DIR/share/applications/reddysim.desktop"
install -m 0644 "$ROOT/assets/reddysim.svg" "$STAGE_DIR/share/icons/hicolor/scalable/apps/reddysim.svg"
install -m 0644 "$ROOT/assets/reddysim-icon.png" "$STAGE_DIR/share/icons/hicolor/256x256/apps/reddysim.png"
cp -R "$ROOT/examples/." "$STAGE_DIR/share/reddysim/examples/"
install -m 0644 "$ROOT/README.md" "$STAGE_DIR/README.md"

echo "4/4 Creating tarball and SHA256SUMS..."
tar -C "$DIST_DIR" -czf "$DIST_DIR/${STAGE_NAME}.tar.gz" "$STAGE_NAME"
(cd "$DIST_DIR" && sha256sum "${STAGE_NAME}.tar.gz" > SHA256SUMS)
rm -rf "$STAGE_DIR"

echo ""
echo "Built release artifacts:"
ls -lh "$DIST_DIR/${STAGE_NAME}.tar.gz" "$DIST_DIR/SHA256SUMS"
cat "$DIST_DIR/SHA256SUMS"
