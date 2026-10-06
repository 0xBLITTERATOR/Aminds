#!/usr/bin/env bash
# R0528: the citation check, run at the tree it was written against (the Gate 3 base, BASE_COMMIT) - because the specification and the ADR cite
# `file:line` of the tree BEFORE the change, and Gate 3 edits those files; the same reason the ratification annotations (which shift the lines of the
# ADRs they touch) are placed after the line numbers the ADR cites. The base tree is extracted into a scratch git repository; the CURRENT
# check_citations.py and the CURRENT ratified ADR are copied over it; the reviewed draft (revision 4), specification and Release Document are
# the base commit's own, and the current specification and Release Document are checked for their ratification edits. Exit 0 iff the check passes.
#   usage: run_check_citations.sh        (from anywhere inside the repository)
set -eu
BASE=b95c68e6
ROOT=$(git rev-parse --show-toplevel)
REL=releases/R0528_Presentation
T=$(mktemp -d "${TMPDIR:-/tmp}/r0528_cc.XXXXXX")
trap 'rm -rf "$T"' EXIT
git -C "$ROOT" archive "$BASE" | tar -x -C "$T"
git -C "$T" init -q
git -C "$T" add -A >/dev/null 2>&1
git -C "$T" -c user.email=check@example.invalid -c user.name=check commit -qm "base $BASE" >/dev/null
cp "$ROOT/$REL/docs/check_citations.py" "$T/$REL/docs/check_citations.py"
# the REVIEWED specification and Release Document (the base commit's) are what the Gate 1/2 assertions read; the current ones are checked separately
mkdir -p "$T/current" && cp "$ROOT/$REL/specs/presentation.md" "$ROOT/$REL/R0528_Presentation.md" "$T/current/"
# logs/ is not tracked: the one log the ADR cites (R0522's final run, "widest boundary 585 lines") is copied from the working tree
mkdir -p "$T/logs" && cp "$ROOT/logs/r0522_final_test_board_method.log" "$T/logs/"
cp "$ROOT/docs/adr/0072-presentation-detached.md" "$T/docs/adr/0072-presentation-detached.md"
# the annotated ADRs are counted from the working tree
mkdir -p "$T/annot" && for a in 0044-hal-display-sink 0046-hal-audio-sink 0058-display-fidelity-mapping 0066-denise-process 0067-paula-output 0068-hal-models-at-the-barrier 0069-complete-hash-and-exporter-record; do cp "$ROOT/docs/adr/$a.md" "$T/annot/$a.md"; done
cd "$T"
R0528_RATIFIED_ADR=docs/adr/0072-presentation-detached.md R0528_ANNOT_DIR="$T/annot" R0528_CURRENT_DIR="$T/current" python3 "$REL/docs/check_citations.py"
