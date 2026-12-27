#!/bin/sh
# REDDY SIM binary installer / uninstaller (Linux x86_64)
# Supports:
#   1. Prebuilt release tarball:  ./install.sh [--prefix DIR]
#   2. One-line remote install:   curl -fsSL https://raw.githubusercontent.com/MISTERNEGATIVE21/reddysim/main/install.sh | sh
#   3. Local source build:        ./install.sh --from-source [--prefix DIR]
#   4. Uninstall:                 ./install.sh --uninstall [--prefix DIR]

set -eu

REPO="MISTERNEGATIVE21/reddysim"
VERSION="0.1.0"
PREFIX="${PREFIX:-$HOME/.local}"
MODE="auto"
DO_UNINSTALL=0
WITH_GUI=1

usage() {
    cat <<EOF
REDDY SIM installer (v${VERSION})

Usage: install.sh [options]

Options:
  --prefix DIR     Install prefix (default: \$HOME/.local)
  --version VER    Release version to download (default: ${VERSION})
  --from-source    Build reddysim and reddysim-gui from the local checkout
  --no-gui         Install CLI/TUI binary only (skip reddysim-gui & desktop entry)
  --uninstall      Remove installed binaries, desktop entry, icons, and examples
  -h, --help       Show this help
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --prefix)
            [ $# -ge 2 ] || { echo "error: --prefix requires a directory" >&2; exit 1; }
            PREFIX="$2"
            shift 2
            ;;
        --prefix=*)
            PREFIX="${1#*=}"
            shift
            ;;
        --version)
            [ $# -ge 2 ] || { echo "error: --version requires a version string" >&2; exit 1; }
            VERSION="${2#v}"
            shift 2
            ;;
        --version=*)
            VERSION="${1#*=}"
            VERSION="${VERSION#v}"
            shift
            ;;
        --from-source)
            MODE="source"
            shift
            ;;
        --no-gui)
            WITH_GUI=0
            shift
            ;;
        --uninstall)
            DO_UNINSTALL=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "error: unknown option: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

BIN_DIR="$PREFIX/bin"
SHARE_DIR="$PREFIX/share"
APP_DIR="$SHARE_DIR/applications"
ICON_SVG_DIR="$SHARE_DIR/icons/hicolor/scalable/apps"
ICON_PNG_DIR="$SHARE_DIR/icons/hicolor/256x256/apps"
EXAMPLES_DIR="$SHARE_DIR/reddysim/examples"

refresh_desktop() {
    if command -v update-desktop-database >/dev/null 2>&1 && [ -d "$APP_DIR" ]; then
        update-desktop-database "$APP_DIR" >/dev/null 2>&1 || true
    fi
    if command -v gtk-update-icon-cache >/dev/null 2>&1 && [ -d "$SHARE_DIR/icons/hicolor" ]; then
        gtk-update-icon-cache -q -t -f "$SHARE_DIR/icons/hicolor" >/dev/null 2>&1 || true
    fi
}

if [ "$DO_UNINSTALL" -eq 1 ]; then
    echo "Removing REDDY SIM from $PREFIX..."
    rm -f "$BIN_DIR/reddysim" \
          "$BIN_DIR/reddysim-gui" \
          "$BIN_DIR/reddysim-tui" \
          "$APP_DIR/reddysim.desktop" \
          "$ICON_SVG_DIR/reddysim.svg" \
          "$ICON_PNG_DIR/reddysim.png"
    rm -rf "$SHARE_DIR/reddysim"
    refresh_desktop
    echo "Uninstalled."
    exit 0
fi

# Resolve script directory cleanly even when piped through sh
SCRIPT_DIR=""
if [ -n "${0:-}" ] && [ -f "$0" ]; then
    SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
fi

install_from_tree() {
    SRC_ROOT="$1"
    mkdir -p "$BIN_DIR"

    echo "Installing binaries to $BIN_DIR..."
    install -m 0755 "$SRC_ROOT/bin/reddysim" "$BIN_DIR/reddysim"

    if [ "$WITH_GUI" -eq 1 ] && [ -f "$SRC_ROOT/bin/reddysim-gui" ]; then
        install -m 0755 "$SRC_ROOT/bin/reddysim-gui" "$BIN_DIR/reddysim-gui"

        mkdir -p "$APP_DIR" "$ICON_SVG_DIR" "$ICON_PNG_DIR"
        # Write absolute Exec path so app launchers find the binary even without PREFIX/bin in session PATH
        sed "s|^Exec=reddysim-gui|Exec=$BIN_DIR/reddysim-gui|" \
            "$SRC_ROOT/share/applications/reddysim.desktop" > "$APP_DIR/reddysim.desktop"
        chmod 0644 "$APP_DIR/reddysim.desktop"
        install -m 0644 "$SRC_ROOT/share/icons/hicolor/scalable/apps/reddysim.svg" "$ICON_SVG_DIR/reddysim.svg"
        install -m 0644 "$SRC_ROOT/share/icons/hicolor/256x256/apps/reddysim.png" "$ICON_PNG_DIR/reddysim.png"
    fi

    if [ -d "$SRC_ROOT/share/reddysim/examples" ]; then
        mkdir -p "$EXAMPLES_DIR"
        cp -R "$SRC_ROOT/share/reddysim/examples/." "$EXAMPLES_DIR/"
    fi

    refresh_desktop
}

build_and_install_from_source() {
    SRC_ROOT="$1"
    command -v blood >/dev/null 2>&1 || { echo "error: blood toolchain not found in PATH" >&2; exit 1; }

    echo "Building reddysim CLI/TUI from source..."
    (cd "$SRC_ROOT" && blood build reddysim.main -o ./reddysim)

    mkdir -p "$BIN_DIR" "$EXAMPLES_DIR"
    install -m 0755 "$SRC_ROOT/reddysim" "$BIN_DIR/reddysim"
    cp -R "$SRC_ROOT/examples/." "$EXAMPLES_DIR/"

    if [ "$WITH_GUI" -eq 1 ]; then
        command -v cmake >/dev/null 2>&1 || { echo "error: cmake not found (use --no-gui for CLI only)" >&2; exit 1; }
        echo "Building reddysim-gui (Qt 6 Quick IDE) from source..."
        if command -v ninja >/dev/null 2>&1; then
            cmake -S "$SRC_ROOT/gui" -B "$SRC_ROOT/gui/build" -G Ninja -DCMAKE_BUILD_TYPE=Release
        else
            cmake -S "$SRC_ROOT/gui" -B "$SRC_ROOT/gui/build" -DCMAKE_BUILD_TYPE=Release
        fi
        cmake --build "$SRC_ROOT/gui/build" -j
        install -m 0755 "$SRC_ROOT/gui/build/reddysim-gui" "$BIN_DIR/reddysim-gui"

        mkdir -p "$APP_DIR" "$ICON_SVG_DIR" "$ICON_PNG_DIR"
        sed "s|^Exec=reddysim-gui|Exec=$BIN_DIR/reddysim-gui|" \
            "$SRC_ROOT/share/reddysim.desktop" > "$APP_DIR/reddysim.desktop"
        chmod 0644 "$APP_DIR/reddysim.desktop"
        install -m 0644 "$SRC_ROOT/assets/reddysim.svg" "$ICON_SVG_DIR/reddysim.svg"
        install -m 0644 "$SRC_ROOT/assets/reddysim-icon.png" "$ICON_PNG_DIR/reddysim.png"
    fi

    refresh_desktop
}

download_and_install() {
    OS="$(uname -s)"
    ARCH="$(uname -m)"
    case "$OS" in
        Linux) OS_TAG="linux" ;;
        *) echo "error: unsupported OS: $OS (prebuilt binaries are currently Linux x86_64)" >&2; exit 1 ;;
    esac
    case "$ARCH" in
        x86_64|amd64) ARCH_TAG="x86_64" ;;
        *) echo "error: unsupported architecture: $ARCH (prebuilt binaries are currently Linux x86_64)" >&2; exit 1 ;;
    esac

    ARCHIVE="reddysim-v${VERSION}-${OS_TAG}-${ARCH_TAG}.tar.gz"
    BASE_URL="https://github.com/${REPO}/releases/download/v${VERSION}"

    TMP_DIR="$(mktemp -d)"
    trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

    echo "Downloading ${ARCHIVE}..."
    if command -v curl >/dev/null 2>&1; then
        curl -fSL --progress-bar "$BASE_URL/$ARCHIVE" -o "$TMP_DIR/$ARCHIVE"
        curl -fsSL "$BASE_URL/SHA256SUMS" -o "$TMP_DIR/SHA256SUMS"
    elif command -v wget >/dev/null 2>&1; then
        wget -q --show-progress "$BASE_URL/$ARCHIVE" -O "$TMP_DIR/$ARCHIVE"
        wget -q "$BASE_URL/SHA256SUMS" -O "$TMP_DIR/SHA256SUMS"
    else
        echo "error: curl or wget is required to download release archives" >&2
        exit 1
    fi

    if command -v sha256sum >/dev/null 2>&1; then
        echo "Verifying SHA-256 checksum..."
        EXPECTED="$(grep "  ${ARCHIVE}\$" "$TMP_DIR/SHA256SUMS" | awk '{print $1}')"
        [ -n "$EXPECTED" ] || { echo "error: checksum entry not found for $ARCHIVE" >&2; exit 1; }
        ACTUAL="$(sha256sum "$TMP_DIR/$ARCHIVE" | awk '{print $1}')"
        [ "$EXPECTED" = "$ACTUAL" ] || { echo "error: checksum mismatch for $ARCHIVE" >&2; exit 1; }
    fi

    tar -xzf "$TMP_DIR/$ARCHIVE" -C "$TMP_DIR"
    EXTRACTED="$TMP_DIR/reddysim-v${VERSION}-${OS_TAG}-${ARCH_TAG}"
    install_from_tree "$EXTRACTED"
}

if [ "$MODE" = "source" ]; then
    [ -n "$SCRIPT_DIR" ] && [ -f "$SCRIPT_DIR/package.blood" ] || {
        echo "error: --from-source must be run from inside the reddysim repository" >&2
        exit 1
    }
    build_and_install_from_source "$SCRIPT_DIR"
elif [ -n "$SCRIPT_DIR" ] && [ -f "$SCRIPT_DIR/bin/reddysim" ]; then
    install_from_tree "$SCRIPT_DIR"
elif [ -n "$SCRIPT_DIR" ] && [ -f "$SCRIPT_DIR/package.blood" ]; then
    build_and_install_from_source "$SCRIPT_DIR"
else
    download_and_install
fi

echo ""
echo "REDDY SIM v${VERSION} installed to ${PREFIX}."
echo "  CLI / TUI:  $BIN_DIR/reddysim"
if [ "$WITH_GUI" -eq 1 ] && [ -f "$BIN_DIR/reddysim-gui" ]; then
    echo "  Qt 6 IDE:   $BIN_DIR/reddysim-gui"
    echo "  Launcher:   $APP_DIR/reddysim.desktop"
fi
echo "  Examples:   $EXAMPLES_DIR"

case ":$PATH:" in
    *":$BIN_DIR:"*) ;;
    *)
        echo ""
        echo "Note: $BIN_DIR is not in your PATH. Add this to your shell profile:"
        echo "  export PATH=\"$BIN_DIR:\$PATH\""
        ;;
esac
