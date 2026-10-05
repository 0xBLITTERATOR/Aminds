#!/bin/bash
# R0526 T-REENTRY - generate ref/reentry_head.txt ONCE, from HEAD's tree (git archive b0e17550, R0529's
# frozen tree, the tree the amendment was drafted against), by compiling reentry.c (public API only)
# against it with the project's flags (build_tree.sh) and running it. The pinned file's sha256 is
# recorded below and checked by this script and by run_reentry.sh, as R0525's ref/ pins its baselines.
#   make_reentry_ref.sh <repo-root> <work-dir>     regenerates into <work-dir> and compares with the pin
#   make_reentry_ref.sh <repo-root> <work-dir> --write   (re)writes ref/reentry_head.txt (a deliberate act)
set -eu
ROOT="$(cd "$1" && pwd)"; WORK="$2"; MODE="${3:-}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BASE_COMMIT="${R0526_BASE_COMMIT:-b0e17550}"
PINNED_SHA256="b8d007393d5fa7c41765dbbf13f0c2801c1812064bc46dfc9153fc1c6735e882"
mkdir -p "$WORK/reentry_base_tree" "$WORK/reentry_base"
WORK="$(cd "$WORK" && pwd)"
if [ ! -f "$WORK/reentry_base_tree/.extracted" ]; then
    (cd "$ROOT" && git archive "$BASE_COMMIT" src include tools) | tar -x -C "$WORK/reentry_base_tree" && touch "$WORK/reentry_base_tree/.extracted"
fi
bash "$HERE/build_tree.sh" "$WORK/reentry_base_tree" "$WORK/reentry_base"
cc -std=c17 -O2 -Wall -Wextra -Werror -I"$WORK/reentry_base_tree/include" -I"$HERE" "$HERE/reentry.c" "$WORK/reentry_base/libm.a" -o "$WORK/reentry_base/reentry_head"
"$WORK/reentry_base/reentry_head" > "$WORK/reentry_base/reentry_head.txt"
got="$(sha256sum "$WORK/reentry_base/reentry_head.txt" | cut -d' ' -f1)"
if [ "$MODE" = "--write" ]; then
    cp "$WORK/reentry_base/reentry_head.txt" "$HERE/ref/reentry_head.txt"
    echo "wrote ref/reentry_head.txt, sha256 $got (record it as PINNED_SHA256 in this script and in run_reentry.sh)"
    exit 0
fi
[ "$got" = "$PINNED_SHA256" ] || { echo "FAIL: HEAD's regenerated output ($got) is not the pinned one ($PINNED_SHA256)"; exit 1; }
cmp -s "$HERE/ref/reentry_head.txt" "$WORK/reentry_base/reentry_head.txt" || { echo "FAIL: ref/reentry_head.txt differs from the regenerated output"; exit 1; }
echo "ref/reentry_head.txt is HEAD's output of $BASE_COMMIT (sha256 $got)"
