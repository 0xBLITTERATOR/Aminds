#!/bin/sh
# build_observe.sh REPO_ROOT BUILD_DIR : builds the Reference exporter from a scratch copy of the tree,
# with a write log of the custom registers (COLOR00-03, SPR0POS/SPR0CTL) and a per-field colour line.
# The tree itself is not modified; the patch is applied to the scratch copy only.
set -e
R=$1; B=$2
rm -rf "$B/tree"; mkdir -p "$B/tree" "$B/gen"
cp -r "$R/reference" "$R/tools" "$R/include" "$R/src" "$B/tree/" 2>/dev/null || true
echo '#define AM_BUILD_ID "r0564-observe"' > "$B/gen/am_build_identity.h"
python3 -I - "$B/tree" <<'PY'
import sys
d = sys.argv[1]
c = d + '/reference/src/machine/am_chipset.c'
s = open(c).read()
old = '''    /*
     * R0446 (ADR-0054 D1) - FLUSH SITE 1 OF 5: A DENISE INPUT IS ABOUT TO'''
assert s.count(old) == 1
new = '''    if (g_obs_f && (reg == 56 || reg == 57 || (reg >= 153 && reg <= 156)))
        fprintf(g_obs_f, "W %u %u %s %04X\\n", g_obs_field, (unsigned)reg, reg == 56 ? "SPR0POS" : reg == 57 ? "SPR0CTL" : "COLOR0x", (unsigned)value);
''' + old
s = s.replace(old, new)
s = '#include <stdio.h>\nFILE *g_obs_f = 0; unsigned g_obs_field = 0; \n' + s
open(c, 'w').write(s)
r = d + '/tools/refexport/refexport.c'
s = open(r).read()
old = 's->prev_frame_hash = s->frame_hash; s->frame_hash = RX_FNV_INIT;'
assert s.count(old) == 1
s = s.replace(old, '''if (g_obs_f) fprintf(g_obs_f, "C %u %03X %03X %03X %03X\\n", (unsigned)s->field, (unsigned)s->m.chipset.den_color[0], (unsigned)s->m.chipset.den_color[1], (unsigned)s->m.chipset.den_color[2], (unsigned)s->m.chipset.den_color[3]);
            g_obs_field = s->field + 1u; ''' + old)
s = '#include <stdio.h>\nextern FILE *g_obs_f; extern unsigned g_obs_field;\n' + s
open(r, 'w').write(s)
m = d + '/tools/refexport/refexport_main.c'
s = open(m).read()
s = s.replace('int main(int argc, char **argv) {\n', 'extern FILE *g_obs_f;\nint main(int argc, char **argv) {\n    { const char *p = getenv("OBS_LOG"); if (p) g_obs_f = fopen(p, "w"); }\n', 1)
open(m, 'w').write(s)
PY
cd "$B/tree"
nice -n 19 gcc -O2 -DNDEBUG -I reference/include -I include -I tools/refexport -I "$B/gen" -o "$B/refexport_obs" \
  tools/refexport/refexport_main.c tools/refexport/refexport.c $(ls reference/src/machine/*.c | grep -v engine_profile)
