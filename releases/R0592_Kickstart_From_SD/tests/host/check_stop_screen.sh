#!/usr/bin/env bash
#
# check_stop_screen.sh - R0592 AT-5 (spec KS-13 AT-5): builds test_stop_screen.c against the real renderer (src/hal/am_stop_screen.c) and against the text of the
# board's wrapper am_fb_rpi4_stop_screen extracted from src/hal/rpi4/am_fb_rpi4.c, runs it (must PASS), then makes MUTANTS (python exact replacement on scratch
# copies, never sed) and requires each to FAIL the test:
#   W1 the wrapper presents the other parity;   W2 the wrapper draws into parity 0 always;   W3 the wrapper flips on the single-buffer fall-back too;
#   R1 the renderer draws into the wrong half;   R2 the renderer's column clip removed (text spills past the width, into the pitch);   R3 the renderer's row clip
#   removed;   R4 the logo drawn one row low;   R5 the text block not centred (x = 0);   R6 a line pitch of 25.
# Scratch under TMPDIR; removed by a trap (find -delete inside the scratch directory, then rmdir of it).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0592_stop.XXXXXX")" || exit 2
case "${W}" in /*/r0592_stop.*) ;; *) echo "unexpected scratch path"; exit 2;; esac
trap 'find "${W}" -maxdepth 1 -type f -delete; rmdir "${W}"' EXIT
FAIL=0
INC=(-I"${ROOT}/src/hal/rpi4" -I"${ROOT}/src/hal" -I"${ROOT}/include")
python3 -I - "${ROOT}/src/hal/rpi4/am_fb_rpi4.c" "${W}/real.inc" <<'PY' || { echo "  [FAIL] extracting am_fb_rpi4_stop_screen"; exit 1; }
import sys
s = open(sys.argv[1]).read()
i = s.index("void am_fb_rpi4_stop_screen(")
j = s.index("\n}\n", i) + 3
open(sys.argv[2], "w").write(s[i:j])
PY
echo "  [PASS] am_fb_rpi4_stop_screen taken verbatim from src/hal/rpi4/am_fb_rpi4.c ($(wc -l < "${W}/real.inc") lines)"
cp "${ROOT}/src/hal/am_stop_screen.c" "${W}/real_render.c"
build_run() {   # build_run <wrap.inc> <renderer.c> <exe>
    gcc -std=gnu11 -O1 -Wall -Wextra -Wno-unused-parameter "${INC[@]}" -DWRAP_INC="\"$1\"" "${HERE}/test_stop_screen.c" "$2" \
        "${ROOT}/src/hal/am_kickstart_rom.c" "${ROOT}/src/hal/rpi4/am_menu_font.c" "${ROOT}/src/hal/rpi4/am_splash_logo.c" -o "$3" > "$3.build.log" 2>&1 || return 99
    "$3" > "$3.out" 2>&1
}
build_run "${W}/real.inc" "${W}/real_render.c" "${W}/t_real"; rc=$?
if [ "${rc}" -eq 0 ]; then echo "  [PASS] the board's text: $(grep -m1 -o '=== [0-9]* checks, 0 failures ===' "${W}/t_real.out")"
else echo "  [FAIL] the board's text fails the test (rc ${rc}):"; head -20 "${W}/t_real.out" "${W}/t_real.build.log" 2>/dev/null; FAIL=1; fi
mutate() {   # mutate <name> -> ${W}/m.inc and ${W}/m_render.c
    python3 -I - "${W}" "$1" <<'PY'
import sys
w, name = sys.argv[1:3]
inc = open(w + "/real.inc").read(); ren = open(w + "/real_render.c").read()
def rep(s, a, b):
    assert s.count(a) == 1, (name, s.count(a), a)
    return s.replace(a, b)
if name == "W1": inc = rep(inc, "am_fb_rpi4_flip(fb, p);", "am_fb_rpi4_flip(fb, 1u - p);")
elif name == "W2": inc = rep(inc, "p = fb->double_buffered ? (fb->back_parity & 1u) : 0u;", "p = 0u;")
elif name == "W3": inc = rep(inc, "    } else {\n        am_fb_rpi4_flush(fb);\n    }", "    } else {\n        am_fb_rpi4_flush(fb);\n        am_fb_rpi4_flip(fb, 0u);\n    }")
elif name == "R1": ren = rep(ren, "row_ptr(base, pitch, (parity & 1u) * height)", "row_ptr(base, pitch, 0u)")
elif name == "R2": ren = rep(ren, "if (px < width) {", "if (1) {")
elif name == "R3": ren = rep(ren, "if (py >= height) {", "if (0) {")
elif name == "R4": ren = rep(ren, "uint32_t y0 = am_stop_screen_top(height);", "uint32_t y0 = am_stop_screen_top(height) + 1u;")
elif name == "R5": ren = rep(ren, "uint32_t tx = am_stop_screen_text_x(width, longest);", "uint32_t tx = 0u;")
elif name == "R6": ren = rep(ren, "(uint32_t)line * AM_STOP_SCREEN_LINE_PITCH", "(uint32_t)line * 25u")
open(w + "/m.inc", "w").write(inc); open(w + "/m_render.c", "w").write(ren)
PY
}
for m in W1 W2 W3 R1 R2 R3 R4 R5 R6; do
    if ! mutate "${m}"; then echo "  [FAIL] ${m}: the mutation did not apply"; FAIL=1; continue; fi
    build_run "${W}/m.inc" "${W}/m_render.c" "${W}/t_${m}"; rc=$?
    if [ "${rc}" -eq 99 ]; then echo "  [FAIL] ${m}: the mutant did not compile"; head -5 "${W}/t_${m}.build.log"; FAIL=1
    elif [ "${rc}" -ne 0 ]; then echo "  [PASS] mutant ${m} KILLED ($(grep -c '\[FAIL\]' "${W}/t_${m}.out") failed checks)"
    else echo "  [FAIL] mutant ${m} SURVIVED"; FAIL=1; fi
done
[ "${FAIL}" -eq 0 ] && echo "R0592 AT-5: ALL CHECKS PASS" || echo "R0592 AT-5: FAIL"
exit "${FAIL}"
