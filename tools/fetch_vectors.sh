#!/bin/sh
# R0367 - fetch and decode the 68000 reference vectors.
#
# The corpus (SingleStepTests/m68000, generated from MAME's microcoded
# core) is ~138 MB and is NOT committed: it is a third-party artefact
# with its own home and its own version, and vendoring it would make
# this repository the authority on somebody else's data.
#
# Usage:  tools/fetch_vectors.sh [DEST] [NAME ...]
#   DEST defaults to ./vectors ; NAME defaults to a small starter set.
set -e
DEST="${1:-vectors}"; shift 2>/dev/null || true
[ "$#" -gt 0 ] || set -- NOP ADD.b ADD.l MOVE.w CMP.l ASL.w LSR.b
BASE="https://github.com/SingleStepTests/m68000/raw/main/v1"
mkdir -p "$DEST/v1"
[ -f "$DEST/decode.py" ] || curl -sSL -o "$DEST/decode.py" \
    "https://raw.githubusercontent.com/SingleStepTests/m68000/main/decode.py"
for n in "$@"; do
    [ -f "$DEST/v1/$n.json" ] && continue
    echo "  fetching $n"
    curl -sSL -o "$DEST/v1/$n.json.bin" "$BASE/$n.json.bin"
done
echo "  decoding (the repository's own decode.py)"
( cd "$DEST" && python3 decode.py >/dev/null )
echo "  ready: $DEST/v1/*.json"
