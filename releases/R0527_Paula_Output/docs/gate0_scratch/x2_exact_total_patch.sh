#!/bin/bash
# R0527 Gate 2 revision 2 (note 2, R-X2-TAIL): X2's deferred run printed its hash only at multiples of 2^20 samples, so the
# last 3.8-5.3 % of each host stream was not compared. This patch, applied after x1_instrument_bus.pl and
# x2_stamped_stream_and_defer.pl, prints the deferred run's stamped-stream hash at EXACTLY the host's total sample count
# (AMINDS_R27_EXACT=<n>) and exits; the pool is 512 records for all three titles.
# usage: x2_exact_total_patch.sh <tree-root>      (a scratch copy of src/ include/ tools/, never the repository)
set -eu
T="$1"
# [Rev 3, C5] the forward declaration of r27_dump2 that this patch used to add as its first line is now added by x2_stamped_stream_and_defer.pl itself (a recipe that needs a step it does not name is not reproducible).
python3 - "$T" <<'PY'
import sys
t = sys.argv[1]
def sub(path, a, b):
    s = open(path).read()
    if s.count(a) != 1:
        sys.exit("anchor [%s] found %d times" % (a, s.count(a)))
    open(path, "w").write(s.replace(a, b))
sub(t + "/src/machine/am_bus.c", "g_r27_sn++;",
    'g_r27_sn++; { const char *e = getenv("AMINDS_R27_EXACT"); if (e && g_r27_sn == strtoul(e, 0, 10)) { fprintf(stderr, "R0527-X2-EXACT samples=%lu stamped_stream_hash=%016llx\\n", g_r27_sn, g_r27_sh); exit(0); } }')
sub(t + "/tools/refexport/refexport.c", 'r27_pool[64]; if (getenv("AMINDS_R27_DEFER") && am_bus_den_defer(&s->m.bus, r27_pool, 64u)',
    'r27_pool[512]; if (getenv("AMINDS_R27_DEFER") && am_bus_den_defer(&s->m.bus, r27_pool, 512u)')
PY
