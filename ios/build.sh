#!/usr/bin/env bash
# DCSS-Korean: build the iPhone/iPad app on macOS.
#
#   ios/build.sh SRC PLATFORM SDL2_DIR SDL2_IMAGE_DIR OUT
#
# SRC       crawl-ref/source after `make ANDROID=1 android` (generated headers,
#           tiles and the data under android-project/app/src/main/assets)
# PLATFORM  iphoneos (device) or iphonesimulator
# OUT       output folder; gets crawl.app (and crawl-ko.ipa for iphoneos)
set -euo pipefail

SRC="$(cd "$1" && pwd)"; PLATFORM="$2"
SDL_SRC="$(cd "$3" && pwd)"; IMG_SRC="$(cd "$4" && pwd)"
mkdir -p "$5"; OUT="$(cd "$5" && pwd)"
HERE="$(cd "$(dirname "$0")" && pwd)"
JNI="$SRC/android-project/jni"
MIN_IOS=14.0
case "$PLATFORM" in
    iphoneos) TARGET="arm64-apple-ios$MIN_IOS"; PLIST_PLATFORM=iPhoneOS ;;
    iphonesimulator) TARGET="arm64-apple-ios$MIN_IOS-simulator"; PLIST_PLATFORM=iPhoneSimulator ;;
    *) echo "unknown platform $PLATFORM" >&2; exit 1 ;;
esac
SDK="$(xcrun --sdk "$PLATFORM" --show-sdk-path)"
CC="$(xcrun --sdk "$PLATFORM" -f clang)"
CXX="$(xcrun --sdk "$PLATFORM" -f clang++)"
JOBS="$(sysctl -n hw.ncpu)"
W="$OUT/work-$PLATFORM"; PREFIX="$W/prefix"
mkdir -p "$W" "$PREFIX/include/SDL2" "$PREFIX/lib"
BASE=(-target "$TARGET" -isysroot "$SDK" -O2 -g0)

# --- SDL2 (CMake) ------------------------------------------------------------
if [ ! -f "$PREFIX/lib/libSDL2.a" ]; then
    cmake -S "$SDL_SRC" -B "$W/sdl" \
        -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT="$PLATFORM" \
        -DCMAKE_OSX_ARCHITECTURES=arm64 \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=$MIN_IOS \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" \
        -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF
    cmake --build "$W/sdl" -j "$JOBS"
    cmake --install "$W/sdl"
fi

# compile helper: obj_dir lang flags... -- sources...
compile() {
    local dir="$1"; shift
    local -a flags=()
    while [ "$1" != "--" ]; do flags+=("$1"); shift; done
    shift
    mkdir -p "$dir"
    printf '%s\n' "$@" | xargs -P "$JOBS" -I{} sh -c '
        src="$1"; shift; obj="$OBJDIR/$(echo "$src" | tr / _).o"
        [ -f "$obj" ] && [ "$obj" -nt "$src" ] && exit 0
        "$@" -c "$src" -o "$obj" || { echo "FAILED: $src" >&2; exit 255; }
    ' _ {} "${flags[@]}"
}
export OBJDIR

lib() {  # lib NAME -> archive all objects in $W/obj-NAME
    rm -f "$PREFIX/lib/lib$1.a"
    xcrun --sdk "$PLATFORM" ar rcs "$PREFIX/lib/lib$1.a" "$W/obj-$1"/*.o
}

# --- SDL2_image (PNG through stb_image) ---------------------------------------
OBJDIR="$W/obj-img"
compile "$OBJDIR" "$CC" "${BASE[@]}" -DLOAD_PNG -DUSE_STBIMAGE -DSDL_IMAGE_USE_COMMON_BACKEND \
    -I"$PREFIX/include/SDL2" -I"$IMG_SRC/include" -I"$IMG_SRC/src" -- \
    $(ls "$IMG_SRC"/src/IMG*.c | grep -v WIC)
lib img
ls "$W/obj-img" | head -30
xcrun --sdk "$PLATFORM" nm "$PREFIX/lib/libimg.a" | grep -E " T _IMG_(Load|isPNG)$" || { echo "SDL2_image has no IMG_Load"; exit 1; }
cp "$IMG_SRC/include/SDL_image.h" "$PREFIX/include/SDL2/"

# --- freetype, lua, sqlite (same sources as the Android build) ---------------
FT="$JNI/freetype"
OBJDIR="$W/obj-ft"
compile "$OBJDIR" "$CC" "${BASE[@]}" -DFT2_BUILD_LIBRARY -I"$FT/include" -- \
    $(for f in base/ftbase base/ftbbox base/ftbdf base/ftbitmap base/ftdebug \
               base/ftfstype base/ftglyph base/ftgasp base/ftinit base/ftsystem \
               autofit/autofit cache/ftcache gzip/ftgzip sfnt/sfnt \
               smooth/ftgrays smooth/ftsmooth truetype/truetype; do
          echo "$FT/src/$f.c"; done)
lib ft

OBJDIR="$W/obj-lua"
compile "$OBJDIR" "$CC" "${BASE[@]}" -DLUA_USE_IOS -I"$JNI/lua/src" -- \
    $(ls "$JNI"/lua/src/*.c | grep -v -e '/lua\.c$' -e '/luac\.c$' -e '/onelua\.c$')
lib lua

OBJDIR="$W/obj-sqlite"
compile "$OBJDIR" "$CC" "${BASE[@]}" -DSQLITE_OMIT_LOAD_EXTENSION \
    -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_LOCKING_STYLE=0 -- "$JNI/sqlite/sqlite3.c"
lib sqlite

# --- crawl -------------------------------------------------------------------
cp "$HERE/ios-port.h" "$HERE/ios-port.mm" "$SRC/"
# config.h was made by the Linux compiler; redo it for iOS (no fdatasync)
( cd "$SRC" && python3 util/configure.py "$CXX -target $TARGET -isysroot $SDK -std=c++11" \
    && rm -f conftest.cc conftest.o && cat config.h )
CRAWL_FLAGS=($(sed -e 's/-DUSE_SOUND//' -e 's/\\"/"/g' "$SRC/.android-cxxflags"))
CRAWL_FLAGS+=(-DDCSS_IOS -Wno-deprecated-declarations
              -I"$SRC" -I"$SRC/rltiles" -I"$PREFIX/include" -I"$PREFIX/include/SDL2"
              -I"$FT/include" -I"$JNI/lua/src" -I"$JNI/sqlite")
SOURCES=$(sed -n 's@^[[:space:]]*\$(CRAWL_PATH)/\([^ \\]*\.cc\).*@\1@p' \
              "$JNI/src/Android.mk")
OBJDIR="$W/obj-crawl"
( cd "$SRC" && compile "$OBJDIR" "$CXX" "${BASE[@]}" "${CRAWL_FLAGS[@]}" -- $SOURCES )
( cd "$SRC" && compile "$OBJDIR" "$CXX" "${BASE[@]}" "${CRAWL_FLAGS[@]}" \
      -x objective-c++ -fobjc-arc -- ios-port.mm )

APP="$OUT/$PLATFORM/crawl.app"
rm -rf "$OUT/$PLATFORM"; mkdir -p "$APP"
"$CXX" "${BASE[@]}" -o "$APP/crawl" "$OBJDIR"/*.o \
    "$PREFIX/lib/libSDL2main.a" "$PREFIX/lib/libSDL2.a" \
    -L"$PREFIX/lib" -limg -lft -llua -lsqlite -lz -liconv \
    -framework UIKit -framework Foundation -framework CoreFoundation \
    -framework CoreGraphics -framework QuartzCore -framework OpenGLES \
    -framework AVFoundation -framework AudioToolbox -framework CoreAudio \
    -framework CoreMotion -framework GameController -framework Metal \
    -framework CoreHaptics -framework CoreBluetooth -framework ImageIO \
    -framework MobileCoreServices -framework CoreVideo
xcrun --sdk "$PLATFORM" strip -x "$APP/crawl" || true

# --- bundle ------------------------------------------------------------------
cp -R "$SRC/android-project/app/src/main/assets/." "$APP/"
sed -e "s/@BUILD@/${GITHUB_RUN_NUMBER:-1}/" -e "s/@PLATFORM_NAME@/$PLIST_PLATFORM/" \
    "$HERE/Info.plist" > "$APP/Info.plist"
plutil -convert binary1 "$APP/Info.plist"
ICON="$SRC/dat/tiles/stone_soup_icon-512x512.png"
for spec in 60x60@2x:120 60x60@3x:180 76x76@2x:152 83.5x83.5@2x:167; do
    name="${spec%%:*}"; px="${spec##*:}"
    sips -z "$px" "$px" "$ICON" --out "$APP/AppIcon${name/@/@}.png" >/dev/null
done
printf 'APPL????' > "$APP/PkgInfo"

if [ "$PLATFORM" = iphoneos ]; then
    rm -rf "$W/ipa"; mkdir -p "$W/ipa/Payload"
    cp -R "$APP" "$W/ipa/Payload/"
    ( cd "$W/ipa" && zip -qry "$OUT/crawl-ko.ipa" Payload )
    ls -la "$OUT/crawl-ko.ipa"
else
    codesign -f -s - "$APP"
fi
echo "built $APP"
