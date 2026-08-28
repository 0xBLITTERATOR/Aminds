#!/bin/sh
# R0417 (ADR-0032 Decision 8) - fetch the DiagROM image the serial
# harness runs.
#
# DiagROM (ChuckyGang/DiagROMV2 - John "Chucky" Hertell's diagnostic ROM)
# is a THIRD-PARTY BINARY with its own home, its own version and its own
# licence. It is FETCHED, NEVER COMMITTED - the conservative reading
# (ADR-0032 D8, m-10) and the same rule tools/fetch_vectors.sh applies
# to the SingleStepTests corpus: vendoring somebody else's artefact
# would make this repository the authority on it.
#
# The destination is gitignored (/diagrom/), and nothing in `verify`
# depends on this script having been run - tools/run_diagrom.py exits
# gracefully with a fetch hint when the image is absent.
#
# Usage:  tools/fetch_diagrom.sh [DEST]
#   DEST defaults to ./diagrom
set -e
DEST="${1:-diagrom}"
NAME="diagrom_nosum.bin"
BASE="https://github.com/ChuckyGang/DiagROMV2/raw/main"

mkdir -p "$DEST"
if [ -f "$DEST/$NAME" ]; then
    echo "  already present: $DEST/$NAME"
else
    echo "  fetching $NAME from ChuckyGang/DiagROMV2"
    curl -fsSL -o "$DEST/$NAME" "$BASE/$NAME"
fi
echo "  ready: $DEST/$NAME"
echo ""
echo "  Run the instrument with:"
echo "    python3 tools/run_diagrom.py --rom $DEST/$NAME"
echo ""
echo "  It is NOT part of 'cmake --build build --target verify', and"
echo "  must not become part of it: the image is fetched rather than"
echo "  committed, so a suite depending on it would fail on a clean"
echo "  checkout (ADR-0032 Decision 8)."
