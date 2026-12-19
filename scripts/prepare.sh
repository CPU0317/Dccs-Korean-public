#!/usr/bin/env bash
# Assemble a buildable DCSS-Korean source tree.
#
#   scripts/prepare.sh [BUILD_DIR]      (default: build/crawl)
#
# 1. clone upstream crawl at the tag in upstream.lock (with submodules)
# 2. apply patches/*.patch
# 3. copy engine/*.{h,cc} into crawl-ref/source
# 4. REPLACE upstream Korean data with ours:
#      translations/ko/descript  -> dat/descript/ko   (upstream ko deleted first)
#      translations/ko/database  -> dat/database/ko
#      translations/ko/strings   -> dat/strings/ko
# 5. install the Korean font into contrib/fonts
#
# Re-running is safe: an existing checkout is reset to the pinned commit.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${1:-$ROOT/build/crawl}"
# shellcheck disable=SC1091
source "$ROOT/upstream.lock"
: "${UPSTREAM_URL:?}" "${UPSTREAM_TAG:?}" "${UPSTREAM_COMMIT:?}"
SUBMODULES="${SUBMODULES:-all}"   # "all" | "console" (lua+sqlite only)

if [ ! -d "$BUILD/.git" ]; then
    mkdir -p "$(dirname "$BUILD")"
    # Prefer the pinned submodule upstream/crawl (original 0.35.0 source)
    # when it is checked out; otherwise clone the tag from GitHub.
    if [ "$(git -C "$ROOT/upstream/crawl" rev-parse HEAD 2>/dev/null)" = "$UPSTREAM_COMMIT" ]; then
        git clone --quiet --no-local "$ROOT/upstream/crawl" "$BUILD"
        git -C "$BUILD" remote set-url origin "$UPSTREAM_URL"
    else
        git clone --quiet --depth 1 --branch "$UPSTREAM_TAG" "$UPSTREAM_URL" "$BUILD"
    fi
fi
cd "$BUILD"
actual="$(git rev-parse HEAD)"
if [ "$actual" != "$UPSTREAM_COMMIT" ]; then
    git fetch --quiet --depth 1 origin "refs/tags/$UPSTREAM_TAG:refs/tags/$UPSTREAM_TAG"
    actual="$(git rev-parse "$UPSTREAM_TAG^{commit}")"
    [ "$actual" = "$UPSTREAM_COMMIT" ] || {
        echo "upstream tag $UPSTREAM_TAG is $actual, expected $UPSTREAM_COMMIT" >&2; exit 1; }
fi
git reset --quiet --hard "$UPSTREAM_COMMIT"
git clean --quiet -fdx crawl-ref/source/dat crawl-ref/source/l10n* 2>/dev/null || true

if [ "$SUBMODULES" = "console" ]; then
    git submodule update --quiet --init --depth 1 \
        crawl-ref/source/contrib/lua crawl-ref/source/contrib/sqlite
else
    git submodule update --quiet --init --depth 1
fi

SRC="$BUILD/crawl-ref/source"

# --- 2. patches -------------------------------------------------------------
for p in "$ROOT"/patches/*.patch; do
    [ -e "$p" ] || continue
    echo "applying $(basename "$p")"
    git apply --whitespace=nowarn "$p"
done

# --- 3. engine sources -------------------------------------------------------
cp "$ROOT"/engine/*.h "$ROOT"/engine/*.cc "$SRC/"

# --- 4. translation data (replacement, not merge) ----------------------------
rm -rf "$SRC/dat/descript/ko" "$SRC/dat/database/ko" "$SRC/dat/strings/ko"
mkdir -p "$SRC/dat/descript/ko" "$SRC/dat/database/ko" "$SRC/dat/strings/ko"
copy_txt() {  # copy only *.txt so _orphans and notes never ship
    local from="$1" to="$2"
    if compgen -G "$from/*.txt" >/dev/null; then cp "$from"/*.txt "$to/"; fi
}
copy_txt "$ROOT/translations/ko/descript" "$SRC/dat/descript/ko"
copy_txt "$ROOT/translations/ko/database" "$SRC/dat/database/ko"
copy_txt "$ROOT/translations/ko/strings"  "$SRC/dat/strings/ko"
# the database loader needs every translated file to exist in English too
for f in "$SRC"/dat/database/ko/*.txt; do
    [ -e "$f" ] || continue
    [ -e "$SRC/dat/database/$(basename "$f")" ] || { echo "stray $f" >&2; exit 1; }
done

# --- 5. font ---------------------------------------------------------------
mkdir -p "$SRC/contrib/fonts"
cp "$ROOT"/fonts/*.ttf "$SRC/contrib/fonts/"

echo "prepared $SRC"
echo "  descript/ko: $(ls "$SRC/dat/descript/ko" | wc -l) files"
echo "  database/ko: $(ls "$SRC/dat/database/ko" | wc -l) files"
echo "  strings/ko:  $(ls "$SRC/dat/strings/ko" | wc -l) files"
