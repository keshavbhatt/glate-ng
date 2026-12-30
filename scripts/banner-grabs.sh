#!/usr/bin/env bash
# The two window grabs behind the store banner and the GitHub preview picture, into
# dist/screenshots/store/. packaging/store-pictures.json names them; the studio's
# store_pictures.py runs this script and composes the pictures.
#
#   scripts/banner-grabs.sh    # needs a dev build (make build), the en-de test model and network
#
# Scratch profiles under build-sdk/, never the owner's own data. Quit any running
# Glate first: a second instance hands over to it and exits.
set -euo pipefail

DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${GLATE_BUILD_DIR:-$DIR/build-sdk}"
OUT="$DIR/dist/screenshots/store"
VERSION=$(sed -nE 's/^project\(glate VERSION ([0-9.]+).*/\1/p' "$DIR/CMakeLists.txt")
mkdir -p "$OUT"

ONLINE_TEXT="Good morning! The train to the old town leaves from platform 4 at half past nine.

Tickets are cheaper online, and children under twelve travel free. You can take a bicycle with you on every train after ten.

The museum opens at eleven. From the station it is a short walk along the river, past the market and over the stone bridge.

Please keep your luggage with you at all times."
OFFLINE_TEXT="Our meeting has moved to Thursday afternoon.

Could you send me the updated report before then? The figures for the last quarter are still missing, and Anna would like to read them first.

We will meet in the small room on the second floor. Coffee and cake are ready from three o'clock.

Thank you, and have a nice weekend."

# shot <name> <light|dark> [VAR=value ...]
shot() {
    local name="$1" theme="$2" profile="$BUILD/banner-profile-$1"
    shift 2
    local conf="$profile/config/org.keshavnrj.ubuntu"
    local models="$profile/data/org.keshavnrj.ubuntu/Glate/models"
    rm -rf "$profile" "$OUT/$name.png"
    mkdir -p "$conf" "$models"
    cp -r "$DIR/third_party/test-models/en-de" "$models/"
    cat > "$conf/Glate.conf" <<CONF
[General]
firstRun=false
shell/whatsNewSeenVersion=$VERSION
shell/translationCount=5
closeToTray=false
voiceGender=0
theme/mode=$theme
appearance/csd=true
CONF
    env XDG_CONFIG_HOME="$profile/config" XDG_DATA_HOME="$profile/data" XDG_CACHE_HOME="$profile/cache" \
        QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME_OVERRIDE=none QT_SCALE_FACTOR=2 \
        GLATE_DEBUG_WINDOW_SIZE=960x600 GLATE_DEBUG_GRAB="$OUT/$name.png,9" \
        "$@" timeout 60 "$DIR/scripts/dev-run.sh" >"$profile/run.log" 2>&1 || true
    [ -s "$OUT/$name.png" ] || { echo "no picture for $name, see $profile/run.log" >&2; exit 1; }
    echo "grabbed $name"
}

shot offline-dark dark GLATE_DEBUG_OFFLINE=1 GLATE_DEBUG_LANGS=en:de GLATE_DEBUG_TEXT="$OFFLINE_TEXT"
shot online-light light GLATE_DEBUG_OFFLINE=0 GLATE_DEBUG_LANGS=en:ja GLATE_DEBUG_TEXT="$ONLINE_TEXT"
