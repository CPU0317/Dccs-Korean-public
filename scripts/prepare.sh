#!/usr/bin/env bash
# Assemble a buildable DCSS-Korean source tree.
#
#   scripts/prepare.sh [BUILD_DIR]      (default: build/crawl)
#
# 1. copy the registered original source upstream/stone_soup-0.35.0
#    (official release package, all contrib libraries included)
#    to BUILD_DIR/crawl-ref
# 2. apply patches/*.patch
# 3. copy engine/*.{h,cc} into crawl-ref/source
# 4. REPLACE upstream Korean data with ours:
#      translations/ko/descript  -> dat/descript/ko   (upstream ko deleted first)
#      translations/ko/database  -> dat/database/ko
#      translations/ko/strings   -> dat/strings/ko
# 4b. install the Korean manual and quick-start guide into docs/
# 5. install the Korean font into contrib/fonts
#
# The original under upstream/ is never modified. Re-running rebuilds the
# copy from scratch (build outputs inside BUILD_DIR are discarded).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${1:-$ROOT/build/crawl}"
# shellcheck disable=SC1091
source "$ROOT/upstream.lock"
: "${UPSTREAM_DIR:?}" "${UPSTREAM_VERSION:?}"
ORIG="$ROOT/$UPSTREAM_DIR"

ver="$(cat "$ORIG/source/util/release_ver")"
[ "$ver" = "$UPSTREAM_VERSION" ] || {
    echo "$ORIG is version $ver, expected $UPSTREAM_VERSION" >&2; exit 1; }

# --- 1. copy original -------------------------------------------------------
rm -rf "$BUILD/crawl-ref"
mkdir -p "$BUILD/crawl-ref"
cp -a "$ORIG/." "$BUILD/crawl-ref/"
SRC="$BUILD/crawl-ref/source"

# --- 2. patches (paths are crawl-ref/source/..., i.e. -p1 from $BUILD) -------
for p in "$ROOT"/patches/*.patch; do
    [ -e "$p" ] || continue
    echo "applying $(basename "$p")"
    patch --quiet --forward --batch -p1 -d "$BUILD" < "$p"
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

# --- 4b. Korean docs (manual and quick-start guide) ------------------------
# The in-game help reads docs/crawl_manual.txt and docs/quickstart.txt. The
# Makefile would rebuild crawl_manual.txt with util/unrest.pl, which wraps
# by bytes and breaks Korean lines, so the .txt files are written here,
# after the sources, and are newer than them: make leaves them alone.
DOCS="$BUILD/crawl-ref/docs"
if [ -f "$ROOT/translations/ko/docs/crawl_manual.rst" ]; then
    cp "$ROOT/translations/ko/docs/crawl_manual.rst" "$DOCS/crawl_manual.rst"
    python3 "$ROOT/tools/unrest_ko.py" --ko \
        < "$DOCS/crawl_manual.rst" > "$DOCS/crawl_manual.txt"
fi
if [ -f "$ROOT/translations/ko/docs/quickstart.md" ]; then
    cp "$ROOT/translations/ko/docs/quickstart.md" "$DOCS/quickstart.md"
    cp "$DOCS/quickstart.md" "$DOCS/quickstart.txt"
fi
touch "$DOCS/crawl_manual.txt" "$DOCS/quickstart.txt" 2>/dev/null || true

# --- 5. font ---------------------------------------------------------------
mkdir -p "$SRC/contrib/fonts"
cp "$ROOT"/fonts/*.ttf "$SRC/contrib/fonts/"

echo "prepared $SRC"
echo "  descript/ko: $(ls "$SRC/dat/descript/ko" | wc -l) files"
echo "  database/ko: $(ls "$SRC/dat/database/ko" | wc -l) files"
echo "  strings/ko:  $(ls "$SRC/dat/strings/ko" | wc -l) files"
