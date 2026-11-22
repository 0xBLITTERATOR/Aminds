#!/bin/bash
# Applies R0565's whole edit script to a tree root (src/machine, include/aminds), in the order Gate 3 made it.
set -e
D="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
for s in edits_a edits_b edits_c edits_c_hdr edits_d edits_ef edits_ef2 edits_f_machine edits_g; do python3 $D/$s.py "$1" >/dev/null; done
python3 - "$1" <<'PY'
import sys
p = sys.argv[1] + "/src/machine/am_timing.c"
s = open(p).read()
a = s.index("            timing->frame += 1u;\n        /*\n         * THE FIELD FLOP")
b = s.index("            if (timing->lace) {", a)
seg = s[a:b]; head = "            timing->frame += 1u;\n"; body = seg[len(head):]
body = "\n".join(("    " + l if l.strip() else l) for l in body.split("\n")[:-1]) + "\n"
open(p, "w").write(s[:a] + head + body + s[b:])
PY
python3 $D/edits_misc.py "$1" >/dev/null
echo "applied to $1"
