#!/usr/bin/env bash
#
# R0532 (ADR-0072 Amendment A1; specs/window_copy.md section 2.6) - THE OBSERVATION CHECK'S ROW (17) AMENDED (R17 writers, R17 (e), R19) AND
# THE BOOT-IMAGE CHECK'S CLONE PATTERNS, PROVED BY MUTATION on a scratch tree.
#
#   P36-P41, P44   each must make tests/check_component_observation.sh FAIL with row (17) and the named rule in its message.
#   P43            the clone case, on tools/check_rpi4_boot_image.sh (C2): run on the real image through wrapper nm/objdump that add (a) a
#                  defined `memcpy.isra.0` whose body contains `bl <memcpy.isra.0>`, (b) an undefined `memcpy.isra.0`; the check must FAIL
#                  "memcpy contains a call to memcpy" and "memcpy is UNDEFINED" - the patterns that preceded this release passed both.
#   PN3-PN5        controls: a comment that names win_pers; a second memcpy( call in a file of the sweep; the boot-image check on an image
#                  with a clean `memcpy.isra.0` (an image with no symbol of the family is the real image's own case).
#   P42            withdrawn in revision 2 (the dependency on boot.S's SCTLR_EL1 constant is gone); the number is not reused.
#   P45            R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579 specs/visible_area.txt 4): the TAIL's
#                  form. A5.D2 composes a presented row from two machine rows: fb_on_line's tail reads line->colour[x] (the next row's periods 0..tail-1)
#                  and R17 (e) (3) now wants exactly two `x + first` and two `x`. P45 rewrites the first `line->colour[x]` (the woven tail) and must
#                  kill with R17 (e) (3). DEVIATION, recorded in R0579's gate3_implementation_notes.txt: the specification names this mutant "P40";
#                  P40 is this file's may_alias mutant and a number here is never reused (P42's rule), so it is P45. The total becomes 10.
#
# Every mutant must be KILLED; the unmutated copy must pass FIRST; an edit whose anchor is not found is an ERROR of the runner, never a pass.
# The repository is never modified (a temporary copy, deleted on exit).
#
# Usage:  bash mutate_window_check.sh <repo-root> <image.elf>      (log: logs/r0532_mutate_window_check.log, by the caller's redirection)
set -u
ROOT="$(cd "${1:-.}" && pwd)"
ELF="${2:-}"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0532_mut.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
T="${WORK}/t"
BAD=0
KILLED=0; TOTAL=0
TCB="${RPI4_TOOLCHAIN_BIN:-/home/francesco/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
FS="src/hal/rpi4/freestanding.c"
MEMC="src/machine/am_memory.c"
DEN="src/machine/am_denise.c"
BUS="src/machine/am_bus.c"
MACH="src/machine/am_machine.c"
REFX="tools/refexport/refexport.c"
MAIN="src/hal/rpi4/main.c"
GUEST="src/hal/rpi4/guest.c"
FBC="src/hal/rpi4/am_fb_rpi4.c"
ROOTCM="CMakeLists.txt"
CO="tests/check_component_observation.sh"
DS="tests/check_denise_process_structure.sh"
BD="tests/check_bus_discipline.sh"
BL="tests/check_blitter_structure.sh"

fresh() {
    rm -rf "${T}"
    mkdir -p "${T}/src" "${T}/include" "${T}/tools" "${T}/tests"
    cp -r "${ROOT}/src/hal" "${T}/src/hal"
    cp -r "${ROOT}/src/machine" "${T}/src/machine"
    cp -r "${ROOT}/include/aminds" "${T}/include/aminds"
    cp -r "${ROOT}/tools/refexport" "${T}/tools/refexport"
    cp "${ROOT}/${ROOTCM}" "${T}/${ROOTCM}"
    cp "${ROOT}/${CO}" "${ROOT}/${DS}" "${ROOT}/${BD}" "${ROOT}/${BL}" "${T}/tests/"
}
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }

# edit <file> <old> <new> [count]: a literal replacement; <old> must occur exactly <count> times (default 1)
edit() {
    OLD="$2" NEW="$3" CNT="${4:-1}" perl -0777 -i -pe '
        BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; $want = $ENV{CNT}; }
        $c = () = /\Q$o\E/g;
        die "anchor found $c time(s), want $want: $o\n" if $c != $want;
        s/\Q$o\E/$n/g;' "${T}/$1" || die "an anchor did not match in $1"
}
# inject <file> <function> <statement>: the statement becomes the first statement of the function's body
inject() {
    FN="$2" STMT="$3" perl -0777 -i -pe '
        BEGIN { $f = $ENV{FN}; $s = $ENV{STMT}; }
        $c = () = /^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{/mg;
        die "function $f found $c time(s), want 1\n" if $c != 1;
        s/(^[A-Za-z_][^\n;{}=]*\b\Q$f\E\s*\([^;{}]*\)\s*\{)/$1\n    $s/m;' "${T}/$1" || die "function $2 not found in $1"
}

kill_pat() {
    local label="$1" script="$2" pat="$3"
    local out rc ok=1
    out="$(cd "${T}" && bash "${script}" 2>&1)"; rc=$?
    printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[FAIL\]' | grep -qE "${pat}" || ok=0
    TOTAL=$((TOTAL + 1))
    if [ "${rc}" -ne 0 ] && [ "${ok}" -eq 1 ]; then
        KILLED=$((KILLED + 1))
        echo "  killed   ${label}"
    else
        BAD=1
        echo "  SURVIVED ${label}: exit ${rc}, no failing line matching /${pat}/"
        printf '%s\n' "${out}" | grep -E '^[[:space:]]+\[(FAIL|PASS)\]' | cut -c1-200 | sed 's/^/             /'
    fi
}
passes() {   # label script
    local out rc
    out="$(cd "${T}" && bash "$2" 2>&1)"; rc=$?
    if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then
        echo "  as required  $1: $2 passes"
    else
        BAD=1; echo "  UNEXPECTED   $1: $2 exit ${rc}"; printf '%s\n' "${out}" | grep -E '\[FAIL\]' | cut -c1-300 | sed 's/^/             /'
    fi
}
# P <label> <row> <rule>: the check must FAIL, with row <row> among the failing lines and "<rule>" in its message
P() { kill_pat "$1" "${CO}" "^[[:space:]]+\\[FAIL\\] \\($2\\).*$3"; }

echo "=== R0532: the observation check's R17 writers, R17 (e), R19 and the boot-image check's clone patterns, by mutation ==="
echo "--- controls"
out="$(cd "${ROOT}" && bash "${CO}" 2>&1)"; rc=$?
if [ "${rc}" -eq 0 ] && ! printf '%s\n' "${out}" | grep -q '\[FAIL\]'; then echo "  as required  PN1: the real tree passes ${CO}"; else BAD=1; echo "  UNEXPECTED   PN1: the real tree does not pass"; printf '%s\n' "${out}" | grep '\[FAIL\]' | cut -c1-300; fi
fresh
passes "PN2: the unmutated scratch copy" "${CO}"
fresh
inject "${GUEST}" guest_run_kickstart '/* win_pers win_line0 win_lines win_per0 am_machine_present_window( guest_set_present_window( memcpy( bus->pres->win_pers = 0u; */'
passes "PN3: a comment naming the window words and calls, in a src/hal function (comment-blind)" "${CO}"
fresh
inject "${MEMC}" am_memory_load_rom 'memcpy(memory->rom, rom, 0u);'
passes "PN4: a second memcpy( call in a file of the sweep (am_memory.c)" "${CO}"

echo "--- P36-P41, P44, P45: mutants of check_component_observation.sh"
fresh; inject "${BUS}" am_bus_present 'bus->pres->win_pers = 0u;'; P "P36 (17) R17: a second writer of win_pers (in am_bus_present)" 17 'R17'
fresh; inject "${REFX}" rx_run 'am_machine_present_window(&s->m, 44u, 256u, 258u, 640u);' ; P "P37 (17) R17 (e) (1): the exporter declares a window (rx_run)" 17 'R17 \(e\) \(1\)'
# R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; A6.D8, specs/full_height.txt FH-4.1, section 4; dated 2026-12-06): the first-line
# argument is now am_fb_rpi4_copy_first_line(&g_fb) (29 on the tall frame, 44 on the 512 frames), so P38's anchor is that call and its literal is the tall frame's 29u; it still
# kills with R17 (e) (2) (a literal fails). Was: 'guest_set_present_window(AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE,' -> 'guest_set_present_window(44u,'.
fresh; edit "${MAIN}" 'guest_set_present_window(am_fb_rpi4_copy_first_line(&g_fb),' 'guest_set_present_window(29u,'; P "P38 (17) R17 (e) (2): main.c passes 29u for the first line" 17 'R17 \(e\) \(2\)'
# R0550 (ADR-0058 A3; specs/presented_area.md 3): an older release's assertion amended in place because a ratified rule changed - the sink's index is now
# `x + first` (first = am_fb_rpi4_pres_first(fb)), so the mutant rewrites THAT expression, and still kills (R17 (e) (3) wants `x + first`, twice).
# R0579 (ADR-0058 A5.D2): P39 is the HEAD's form (the head reads colour[x + first]; perl's s/// without /g rewrites the first site, the woven head);
# the TAIL's form (colour[x]) has its own mutant, P45, below. An older release's assertion amended in place because a ratified rule changed.
fresh; perl -0777 -i -pe 's/line->colour\[x\s*\+\s*first\]/line->colour[x + 241u]/' "${T}/${FBC}" || die "P39 edit"; grep -q 'colour\[x + 241u\]' "${T}/${FBC}" || die "P39 anchor"
P "P39 (17) R17 (e) (3): fb_on_line's head reads line->colour[x + 241u] (R0579: the head's form)" 17 'R17 \(e\) \(3\)'
fresh; perl -0777 -i -pe 's/line->colour\[x\]/line->colour[x + 1u]/' "${T}/${FBC}" || die "P45 edit"; grep -q 'colour\[x + 1u\]' "${T}/${FBC}" || die "P45 anchor"
P "P45 (17) R17 (e) (3): fb_on_line's tail reads line->colour[x + 1u] (R0579, A5.D2: the tail's form)" 17 'R17 \(e\) \(3\)'
fresh; edit "${FS}" 'typedef uint64_t am_u64 __attribute__((may_alias));' 'typedef uint64_t am_u64;'; P "P40 (17) R19 (2): may_alias removed from am_u64" 17 'R19 \(2\)'
fresh; edit "${FS}" '    size_t i = 0u;

    if (n >= 16u) {' '    size_t i = 0u;
    __builtin_memcpy(d, s, 8u);

    if (n >= 16u) {'; P "P41 (17) R19 (2): a call (__builtin_memcpy) in memcpy's body" 17 'R19 \(2\)'
fresh; edit "${FS}" 'typedef uint32_t am_u32 __attribute__((may_alias));' 'typedef uint32_t am_u32 __attribute__((may_alias, aligned(1)));'; P "P44 (17) R19 (2): aligned(1) added to am_u32 (revision 1's form)" 17 'R19 \(2\)'

echo "--- P43, PN5: the boot-image check's clone patterns (tools/check_rpi4_boot_image.sh), on ${ELF:-<no image given>}"
if [ -z "${ELF}" ] || [ ! -f "${ELF}" ]; then BAD=1; echo "  ERROR (runner): no image .elf given - P43 not run"; else
IMG="$(dirname "${ELF}")/kernel8.img"
mkdir -p "${WORK}/w"
cat > "${WORK}/w/objdump" <<WRAPEND
#!/usr/bin/env bash
"${TCB}/aarch64-none-elf-objdump" "\$@"
case "\$*" in *-d*) case "\${CLONE:-}" in
  selfcall) printf '\n0000000000090000 <memcpy.isra.0>:\n   90000:\t94000000 \tbl\t90000 <memcpy.isra.0>\n\n';;
  clean)    printf '\n0000000000090000 <memcpy.isra.0>:\n   90000:\td65f03c0 \tret\n\n';;
esac;; esac
WRAPEND
cat > "${WORK}/w/nm" <<WRAPEND
#!/usr/bin/env bash
case "\${CLONE:-}:\$*" in
  undef:*-u*) "${TCB}/aarch64-none-elf-nm" "\$@"; echo "                 U memcpy.isra.0";;
  undef:*)    "${TCB}/aarch64-none-elf-nm" "\$@" | grep -vE ' [Tt] memcpy(\.[A-Za-z0-9_.]+)?\$';;
  selfcall:*|clean:*) "${TCB}/aarch64-none-elf-nm" "\$@" | grep -vE ' [Tt] memcpy(\.[A-Za-z0-9_.]+)?\$'; case "\$*" in *-u*) ;; *) echo "0000000000090000 T memcpy.isra.0";; esac;;
  *) "${TCB}/aarch64-none-elf-nm" "\$@";;
esac
WRAPEND
chmod +x "${WORK}/w/objdump" "${WORK}/w/nm"
run_img() { CLONE="$1" RPI4_OBJDUMP="${WORK}/w/objdump" RPI4_NM="${WORK}/w/nm" RPI4_READELF="${TCB}/aarch64-none-elf-readelf" bash "${ROOT}/tools/check_rpi4_boot_image.sh" "${ELF}" "${IMG}" 2>&1; }
o0="$(run_img none)"
if printf '%s\n' "$o0" | grep -q '\[FAIL\]'; then BAD=1; echo "  UNEXPECTED   PN5a: the real image with pass-through wrappers fails"; printf '%s\n' "$o0" | grep '\[FAIL\]' | cut -c1-200; else echo "  as required  PN5a: the real image through the pass-through wrappers passes ($(printf '%s\n' "$o0" | grep -c '\[PASS\]') PASS, 0 FAIL)"; fi
o1="$(run_img selfcall)"; TOTAL=$((TOTAL+1))
if printf '%s\n' "$o1" | grep -q '\[FAIL\] memcpy contains a call to memcpy'; then KILLED=$((KILLED+1)); echo "  killed   P43a: a defined memcpy.isra.0 whose body calls itself: [FAIL] memcpy contains a call to memcpy"; else BAD=1; echo "  SURVIVED P43a"; printf '%s\n' "$o1" | grep -i memcpy | cut -c1-200; fi
o2="$(run_img undef)"; TOTAL=$((TOTAL+1))
if printf '%s\n' "$o2" | grep -q '\[FAIL\] memcpy is UNDEFINED'; then KILLED=$((KILLED+1)); echo "  killed   P43b: memcpy.isra.0 undefined: [FAIL] memcpy is UNDEFINED"; else BAD=1; echo "  SURVIVED P43b"; printf '%s\n' "$o2" | grep -i memcpy | cut -c1-200; fi
o3="$(run_img clean)"
if printf '%s\n' "$o3" | grep -q '\[FAIL\]'; then BAD=1; echo "  UNEXPECTED   PN5b: an image with a clean memcpy.isra.0 fails"; printf '%s\n' "$o3" | grep '\[FAIL\]' | cut -c1-200; else echo "  as required  PN5b: an image with a clean memcpy.isra.0 passes"; fi
fi

echo
echo "check_component_observation.sh mutants: ${KILLED} of ${TOTAL} killed (all P36-P41, P44, P45 and P43a/b counted)"
# R0579: the count is 10 (P45 added, A5.D2's tail form)
if [ "${BAD}" -eq 0 ] && [ "${TOTAL}" -eq 10 ]; then echo "ALL KILLED (P36-P41, P43a, P43b, P44, P45 = 10), every control as required"; exit 0; fi
echo "FAILED: a control or a mutant did not behave as required (or the mutant count is not 10)"
exit 1
