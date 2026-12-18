#!/bin/sh
# build.sh - build the Muzitron MPC plugin on Linux Mint (no git, no sudo, no Docker needed).
#
#   ./build.sh                 # standalone MPC builds (32-bit + 64-bit ARM) + desktop (Windows/macOS) builds
#   ./build.sh --no-desktop    # standalone MPC builds only (quicker)
#   ./build.sh --test          # also render test/muzitron-phrase.wav after building
#
# Needs: python3 (3.9+) and the MPC Plugin SDK, downloaded as a zip from
#   https://github.com/inmusic-software/mpc-plugin-builder-sdk  (green "Code" button > Download ZIP)
# and unzipped. Tell this script where it is with SDK=..., e.g.
#   SDK=/home/wes/mpc-plugin-builder-sdk-main ./build.sh
# The first build downloads the Zig cross compiler (~50 MB) into the SDK's .sdk-tools/ (internet needed once).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
if [ -z "$SDK" ]; then SDK="$HOME/mpc-plugin-builder-sdk-main"; fi
DESKTOP="--desktop"
TEST=""
for a in "$@"; do
  case "$a" in
    --no-desktop) DESKTOP="" ;;
    --test) TEST=1 ;;
    *) echo "unknown option: $a"; exit 1 ;;
  esac
done
if [ ! -f "$SDK/tools/build.py" ]; then
  echo "MPC Plugin SDK not found at: $SDK"
  echo "Download the zip from https://github.com/inmusic-software/mpc-plugin-builder-sdk, unzip it,"
  echo "then run:  SDK=/path/to/mpc-plugin-builder-sdk-main $0"
  exit 1
fi
python3 "$SDK/tools/build.py" "$HERE/Muzitron" $DESKTOP

OUT="$HERE/Muzitron/build/Wes Howe - VST - Muzitron"
DEST="$HERE/VST2 Plugins/Wes Howe - VST - Muzitron"
rm -rf "$DEST"; mkdir -p "$HERE/VST2 Plugins"
cp -r "$OUT" "$DEST"
printf 'Muzitron 1.0.0\nBuilt %s\n' "$(date '+%Y-%m-%d %H:%M')" > "$DEST/VERSION.txt"

if [ -n "$TEST" ]; then
  mkdir -p "$HERE/test"
  MPC_PLUGIN_FOLDER="$OUT" "$SDK/.sdk-tools/host_sim" "$HERE/Muzitron/build/native/muzitron.so" render \
    --out "$HERE/test/muzitron-phrase.wav" --seconds 9 \
    --notes 0:69:100:0.45,0.5:72:100:0.45,1.0:76:100:0.9,1.85:74:100:0.4,2.25:72:100:0.4,2.65:71:100:0.4,3.05:69:100:1.6,5.0:81:100:0.3,5.25:84:100:0.3,5.5:81:100:0.3,5.75:79:100:2.0 \
    --bend 7.0:0,7.2:0.5,7.6:0
fi
echo ""
echo "Done. Copy this folder to the MPC:"
echo "  $DEST"
echo "into a folder named exactly 'VST2 Plugins' at the top of an SD card / USB drive / the internal drive."
