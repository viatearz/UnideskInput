#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

CONFIG="${CONFIG:-Release}"
SDK="${SDK:-iphoneos}"
ARCH="${ARCH:-arm64}"
OUTPUT_NAME="${OUTPUT_NAME:-UnideskInput.dylib}"
DIST_DIR="${DIST_DIR:-$ROOT/dist}"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"

MIN_VERSION="15.0"

case "$CONFIG" in
  Release)
    OPTIMIZATION="-Os"
    ;;
  Debug)
    OPTIMIZATION="-O0"
    ;;
  *)
    echo "error: unsupported CONFIG $CONFIG" >&2
    exit 1
    ;;
esac

SDK_PATH="$(xcrun --sdk "$SDK" --show-sdk-path)"

COMMON_FLAGS=(
  -arch "$ARCH"
  -mios-version-min="$MIN_VERSION"
  -isysroot "$SDK_PATH"
  -std=gnu++20
  -fvisibility=hidden
  -fno-common
  "$OPTIMIZATION"
  -g
  -I"$ROOT/src"
  -I"$ROOT/include"
)

if [[ "$CONFIG" == "Debug" ]]; then
  COMMON_FLAGS+=(-DDEBUG=1)
else
  COMMON_FLAGS+=(-DNS_BLOCK_ASSERTIONS=1)
fi

# The link order matters: every game archive first, the core archive last.
LIBRARIES=(
  il2cpp_genshin
  il2cpp_star_rail
  il2cpp_zzz
  il2cpp_arknights
  il2cpp_nikke
  il2cpp_endfield
  il2cpp_lumin
  il2cpp_azur_promilia
  il2cpp_core
)

FRAMEWORKS=(UIKit CoreGraphics GameController QuartzCore)

SOURCES=()
while IFS= read -r source; do
  SOURCES+=("$source")
done < <(find src \( -name '*.cpp' -o -name '*.mm' \) | sort)

if [[ ${#SOURCES[@]} -eq 0 ]]; then
  echo "error: no sources under $ROOT/src" >&2
  exit 1
fi

OBJECT_DIR="$BUILD_DIR/obj"
rm -rf "$OBJECT_DIR"
mkdir -p "$OBJECT_DIR" "$DIST_DIR"

echo "==> compiling ${#SOURCES[@]} sources for $SDK/$ARCH ($CONFIG)"
OBJECTS=()
for source in "${SOURCES[@]}"; do
  object="$OBJECT_DIR/${source%.*}.o"
  mkdir -p "$(dirname "$object")"
  if [[ "$source" == *.mm ]]; then
    xcrun --sdk "$SDK" clang++ "${COMMON_FLAGS[@]}" -fobjc-arc -c "$source" -o "$object"
  else
    xcrun --sdk "$SDK" clang++ "${COMMON_FLAGS[@]}" -c "$source" -o "$object"
  fi
  OBJECTS+=("$object")
done

LIBRARY_FLAGS=()
for library in "${LIBRARIES[@]}"; do
  LIBRARY_FLAGS+=(-l"$library")
done

FRAMEWORK_FLAGS=()
for framework in "${FRAMEWORKS[@]}"; do
  FRAMEWORK_FLAGS+=(-framework "$framework")
done

echo "==> linking $OUTPUT_NAME"
# The plugin is injected, so the dylib exports nothing.
xcrun --sdk "$SDK" clang++ \
  -arch "$ARCH" \
  -mios-version-min="$MIN_VERSION" \
  -isysroot "$SDK_PATH" \
  "$OPTIMIZATION" \
  -g \
  -dynamiclib \
  -install_name "/usr/local/lib/$OUTPUT_NAME" \
  -compatibility_version 1 \
  -current_version 1 \
  -fobjc-link-runtime \
  -Wl,-dead_strip \
  -Wl,-exported_symbols_list,/dev/null \
  "${OBJECTS[@]}" \
  -L"$ROOT/lib" \
  "${LIBRARY_FLAGS[@]}" \
  "${FRAMEWORK_FLAGS[@]}" \
  -o "$DIST_DIR/$OUTPUT_NAME"

if [[ -n "${CODESIGN_IDENTITY:-}" ]]; then
  codesign --force --sign "$CODESIGN_IDENTITY" "$DIST_DIR/$OUTPUT_NAME"
fi

echo "==> dylib"
echo "$DIST_DIR/$OUTPUT_NAME"
shasum -a 256 "$DIST_DIR/$OUTPUT_NAME"
