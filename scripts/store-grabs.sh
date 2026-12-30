#!/usr/bin/env bash
# The store screenshots: plain grabs of the real app, 1920 by 1080, into dist/screenshots/store/.
# packaging/store-pictures.json names them in order, with their headlines and captions; the
# studio's store_pictures.py runs this script, composes the pictures and writes the README's part.
#
#   scripts/store-grabs.sh    # needs a dev build (make build), the test models and network
#
# Every picture has a scratch profile of its own under build-sdk/, never the owner's own data.
set -euo pipefail

DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${GLATE_BUILD_DIR:-$DIR/build-sdk}"
OUT="$DIR/dist/screenshots/store"
WORK="$BUILD/store-grabs"
VERSION=$(sed -nE 's/^project\(glate VERSION ([0-9.]+).*/\1/p' "$DIR/CMakeLists.txt")

[ -x "$BUILD/src/glate" ] || { echo "no dev build in $BUILD: run make build" >&2; exit 1; }
for pair in en-de de-en; do
    [ -f "$DIR/third_party/test-models/$pair/model.json" ] || {
        echo "test models missing: python3 tools/models/models.py install third_party/test-models en-de de-en" >&2
        exit 1
    }
done
rm -rf "$WORK"
mkdir -p "$OUT" "$WORK"
# The languages list with real sizes, read from a local file.
python3 "$DIR/tools/models/models.py" catalog "$WORK/catalog.json" \
    --base-url "https://github.com/keshavbhatt/glate-ng/releases/download/models/" >/dev/null

TRAVEL="Good morning! The train to the old town leaves from platform 4 at half past nine.

Tickets are cheaper online, and children under twelve travel free. You can take a bicycle with you on every train after ten.

The museum opens at eleven. From the station it is a short walk along the river, past the market and over the stone bridge.

If you like quiet places, visit the garden behind the library. It is open until sunset, and the café there bakes its own bread.

Please keep your luggage with you at all times."
MEETING="Our meeting has moved to Thursday afternoon.

Could you send me the updated report before then? The figures for the last quarter are still missing, and Anna would like to read them first.

We will meet in the small room on the second floor. Coffee and cake are ready from three o'clock.

After the meeting we are all going to the new restaurant by the harbour. Let me know if you would like to join us, so that I can book a table.

Thank you, and have a nice weekend."
RECIPE="Peel the potatoes and cut them into thin slices.
Heat the oil in a wide pan.
Cook the potatoes slowly for twenty minutes.
Beat the eggs with a pinch of salt.
Add the potatoes to the eggs and let them rest.
Pour everything back into the pan.
Turn the omelette over with a plate.
Serve it warm, with bread and a green salad."

# shot <name> <light|dark> <seconds> [VAR=value ...]
shot() {
    local name="$1" theme="$2" seconds="$3" home="$WORK/$1"
    shift 3
    local conf="$home/config/org.keshavnrj.ubuntu" data="$home/data/org.keshavnrj.ubuntu/Glate"
    mkdir -p "$conf" "$data/models" "$home/tmp" "$home/run"
    chmod 700 "$home/run"
    cp -r "$DIR/third_party/test-models/"{en-de,de-en} "$data/models/"
    python3 "$DIR/scripts/store-history.py" "$data/history"
    cat > "$conf/Glate.conf" <<CONF
[General]
firstRun=false
shell/whatsNewSeenVersion=$VERSION
shell/translationCount=5
closeToTray=false
theme/mode=$theme
appearance/csd=true
CONF
    rm -f "$OUT/$name.png"
    env XDG_CONFIG_HOME="$home/config" XDG_DATA_HOME="$home/data" XDG_CACHE_HOME="$home/cache" TMPDIR="$home/tmp" \
        QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME_OVERRIDE=none QT_SCALE_FACTOR="${SCALE:-1.5}" \
        GLATE_MODELS_CATALOG_URL="file://$WORK/catalog.json" \
        GLATE_DEBUG_WINDOW_SIZE="${WINDOW:-1280x720}" GLATE_DEBUG_GRAB="$OUT/$name.png,$seconds" \
        "$@" timeout 60 "$DIR/scripts/dev-run.sh" >"$home/run.log" 2>&1 || true
    [ -s "$OUT/$name.png" ] || { echo "no picture for $name, see $home/run.log" >&2; return 1; }
    echo "grabbed $name"
}

online=(GLATE_DEBUG_OFFLINE=0)
offline=(GLATE_DEBUG_OFFLINE=1 GLATE_DEBUG_LANGS=en:de)
jobs=()
# The main window alone would be half empty at that size: a smaller one, drawn larger.
SCALE=2 WINDOW=960x540 shot 01-translate light 9 "${online[@]}" GLATE_DEBUG_LANGS=en:es GLATE_DEBUG_TEXT="$TRAVEL" & jobs+=($!)
SCALE=2 WINDOW=960x540 shot 02-offline dark 9 "${offline[@]}" GLATE_DEBUG_TEXT="$MEETING" & jobs+=($!)
shot 03-line-by-line light 9 "${online[@]}" GLATE_DEBUG_LANGS=en:ja GLATE_DEBUG_TEXT="$RECIPE" \
    GLATE_DEBUG_OPEN=linebyline & jobs+=($!)
shot 04-languages dark 9 "${offline[@]}" GLATE_DEBUG_TEXT="$MEETING" GLATE_DEBUG_OPEN=offline & jobs+=($!)
failed=0
for job in "${jobs[@]}"; do wait "$job" || failed=1; done
jobs=()
shot 05-history light 7 "${offline[@]}" GLATE_DEBUG_TEXT="$MEETING" GLATE_DEBUG_OPEN=history & jobs+=($!)
shot 06-share dark 9 "${online[@]}" GLATE_DEBUG_LANGS=en:fr GLATE_DEBUG_TEXT="$TRAVEL" GLATE_DEBUG_OPEN=share & jobs+=($!)
shot 07-settings light 8 "${offline[@]}" GLATE_DEBUG_TEXT="$MEETING" GLATE_DEBUG_OPEN=settings & jobs+=($!)
for job in "${jobs[@]}"; do wait "$job" || failed=1; done
exit "$failed"
