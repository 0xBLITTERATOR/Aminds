#!/usr/bin/env bash
# check_r0562_emitter.sh - R0562: the grammar the REAL emitter prints is the grammar the reader parses (specs/core0_probe.md section 5). Compiles src/hal/rpi4/core0_probe.c on the host (-std=c17 -Wall -Wextra -Werror,
# AM_CORES_C0P) with the cycle read and the UART stubbed, runs it, wraps the output in a banner and status lines, and reads it with tests/target/r0562_map.py's parser (read()).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0562_emit.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
nice -n 19 gcc -std=c17 -Wall -Wextra -Werror -DAM_CORES_C0P=1 -I "${ROOT}/include" -I "${ROOT}/src/hal/rpi4" -o "${X}/emit" "${HERE}/test_c0p_emitter.c" "${ROOT}/src/hal/rpi4/core0_probe.c" 2> "${X}/cc.err" || { echo "  [FAIL] the emitter does not compile"; head -5 "${X}/cc.err"; exit 1; }
"${X}/emit" > "${X}/out.txt"
{ echo "=== Aminds IMAGE: r0562-probe [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on core0-probe=on disk=spooky_town_fixed.adf] ==="
  head -1 "${X}/out.txt"
  for t in 5 10; do echo "[R0449 KS] t=${t}s frame=1 pc=\$00C5B5B8 ratio=96 pmu: inst=1 cyc=1 ipc_x100=1 w=0 throttled=0x00000000 temp_mC=1"; grep "^\[C0P\] ${t} " "${X}/out.txt"; done; } > "${X}/cap.log"
python3 -I -B - "${ROOT}/releases/R0562_Core0_HAL/tests/target" "${X}/cap.log" <<'PY'
import sys, importlib.util
spec = importlib.util.spec_from_file_location("r0562_map", sys.argv[1] + "/r0562_map.py"); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
banner, cal, wins, notes = m.read(open(sys.argv[2]).read().split("\n"))
ok = banner and cal is not None and sorted(wins) == [5, 10] and not notes and all(w["S"] is not None and w["W"]["lines"] == 1000 for w in wins.values())
S = wins[5]["S"]
ok = ok and S["step"][0] == 1000 and S["pres"][0] == 1000 and S["draw"][0] == 1000 and S["digd"][0] == 1000 and S["digp"][0] == 1000 and S["sink"][0] == 0 and S["step"][1] > 0
print("  [%s] the real emitter's calibration, W and S lines parse (banner %s, cal %s, windows %s, notes %s); the second window's counts restart from zero (%s)" % ("PASS" if ok else "FAIL", banner, cal, sorted(wins), notes, wins[10]["S"]["step"][0] == 1000))
sys.exit(0 if ok and wins[10]["S"]["step"][0] == 1000 else 1)
PY
