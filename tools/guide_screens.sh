#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Sample Found
#
# Redraws the guide's screenshots (docs/images/screens/*.png) from the current build, in the
# PHOS HI palette, so the guide shows Found OS as it is. Each picture is the app's own drawing of
# the preview with the same name (build/foundos --melodee-preview, at 640 x 480), so a page that
# changes in a later build is refreshed by running this again after that build.
#
#   tools/guide_screens.sh             replace the guide's pictures
#   tools/guide_screens.sh --to DIR    write them to DIR instead, to compare first
#
# Needs build/foundos built (./build.sh) and Docker with the melodee-builder image. A picture with
# no preview of its name (and none in ALIASES) is left as it is and listed; one the guide shows
# that isn't in the folder yet is drawn. Nothing here touches a unit, a card or docs/images/guide.
set -eu
OUT=docs/images/screens
if [ "${1:-}" = "--to" ]; then
    [ -n "${2:-}" ] || { echo "--to needs a folder" >&2; exit 1; }
    mkdir -p "$2"; OUT=$(cd "$2" && pwd)
fi
cd "$(dirname "$0")/.."
[ -f docs/GUIDE.md ] && [ -d docs/images/screens ] || { echo "Not a Found OS checkout: $(pwd)" >&2; exit 1; }
[ -x build/foundos ] || { echo "No build/foundos: build it first (./build.sh)" >&2; exit 1; }

# The palette by name, its number read from the program's own list, so a reorder can't pick another.
PALETTE_NAME=${PALETTE_NAME:-PHOS HI}
PALETTE=$(grep -oE '^ *\{"[A-Z ]+", 0x' src/melodee/ui/palettes.h | sed -E 's/^ *\{"([^"]+)".*/\1/' |
          awk -v want="$PALETTE_NAME" '$0 == want { print NR - 1; exit }')
[ -n "$PALETTE" ] || { echo "No palette named $PALETTE_NAME in src/melodee/ui/palettes.h" >&2; exit 1; }

# A picture drawn from a source newer than the program would show the program, not the source.
NEWER=$(find src core/src -type f \( -name '*.cpp' -o -name '*.h' -o -name '*.c' \) -newer build/foundos | head -5)
if [ -n "$NEWER" ] && [ "${ALLOW_STALE:-0}" != 1 ]; then
    echo "Source newer than build/foundos (build first, or ALLOW_STALE=1):" >&2; echo "$NEWER" >&2; exit 1
fi

# Pictures whose preview has another name: picture:preview.
ALIASES="keygroupinfo:kginfo stagekitfollow:stagesamplefollow"
preview_of() {
    for pair in $ALIASES; do [ "${pair%%:*}" = "$1" ] && { echo "${pair#*:}"; return; }; done
    echo "$1"
}

# Every picture in the folder, and any the guide shows that isn't there yet (a new one is drawn the first time).
SCREENS=$( (ls docs/images/screens/*.png 2>/dev/null | sed 's#.*/##; s#\.png$##';
            grep -rhoE 'images/screens/[A-Za-z0-9_@-]+\.png' docs | sed 's#.*/##; s#\.png$##') | sort -u)
NAMES=""
for name in $SCREENS; do
    NAMES="$NAMES $(preview_of "$name")"
done

TMP=$(mktemp -d "${TMPDIR:-/tmp}/guide-screens.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
echo "Drawing $(echo $NAMES | wc -w | tr -d ' ') pictures from build/foundos (SHA-256 $(shasum -a 256 build/foundos | cut -c1-8)) in $PALETTE_NAME (palette $PALETTE)"
# A page whose text is cut or under the size floor fails the run, and nothing is replaced.
if ! docker run --rm --platform linux/arm64 -v "$PWD:/work:ro" -v "$TMP:/out" -w /work \
       -e MELODEE_PALETTE="$PALETTE" melodee-builder sh -c "build/foundos --melodee-preview /out $NAMES" > "$TMP/run.log" 2>&1; then
    cat "$TMP/run.log" >&2; echo "The preview run failed: nothing replaced" >&2; exit 1
fi
grep MELODEE_PREVIEW "$TMP/run.log"

replaced=0; same=0; missing=""
for name in $SCREENS; do
    f=docs/images/screens/$name.png
    src="$TMP/$(preview_of "$name")@2x.png"
    if [ ! -f "$src" ]; then missing="$missing $name"; continue; fi
    if [ "$OUT" = docs/images/screens ] && [ -f "$f" ] && cmp -s "$src" "$f"; then same=$((same + 1)); continue; fi
    cp "$src" "$OUT/$name.png" && chmod 644 "$OUT/$name.png"
    replaced=$((replaced + 1))
done
echo "Written to $OUT: $replaced, already the same: $same"
[ -z "$missing" ] || echo "No preview, left as they are:$missing"
