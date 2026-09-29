#!/usr/bin/env bash
# R0502 — the disposition sweep. For every releases/RNNNN_*/ directory:
# find the Release Document (RNNNN_Name.md at the folder root, Manifest
# §30.2) and the first line carrying a disposition marker. Prints a
# Markdown table; exits 1 if any release has no document or no marker,
# unless it is named in carried.txt (a release carried open, on record).
# Markers are the words the project's own freeze blocks and status lines
# use; a research record (Roadmap §6) declares itself RESEARCH RECORD.
set -u
cd "$(dirname "$0")/../../../.." || exit 2
CARRIED="releases/R0502_Reference_Disposition/tests/host/carried.txt"
RE='FROZEN|SHIPPED|ABANDONED|RETIRED|Identifier retired|RELEASE CLOSED|RESEARCH RECORD|MERGED 20[0-9][0-9]|Gate 5 \(merge\) done'
rc=0; n=0; m=0; c=0
echo "| release | marker line | text |"; echo "|---|---|---|"
for d in releases/R[0-9][0-9][0-9][0-9]_*/; do
  b=$(basename "$d"); id=${b%%_*}; n=$((n+1)); f=$(ls "$d$id"_*.md 2>/dev/null | head -1); f=${f:-"$d$b.md"}
  if [ ! -f "$f" ]; then
    echo "| $b | — | **NO RELEASE DOCUMENT** |"; rc=1; continue
  fi
  hit=$(grep -n -m1 -E "$RE" "$f" || true)
  if [ -n "$hit" ]; then
    m=$((m+1)); l=${hit%%:*}; t=$(printf '%s' "${hit#*:}" | cut -c1-90 | sed 's/|/\\|/g')
    echo "| $b | $l | $t |"
  elif grep -q -x "$id" "$CARRIED" 2>/dev/null; then
    c=$((c+1)); echo "| $b | — | CARRIED OPEN (carried.txt) |"
  else
    echo "| $b | — | **NO DISPOSITION** |"; rc=1
  fi
done
echo; echo "releases=$n with-marker=$m carried=$c undispositioned=$((n-m-c)) rc=$rc"
exit $rc
