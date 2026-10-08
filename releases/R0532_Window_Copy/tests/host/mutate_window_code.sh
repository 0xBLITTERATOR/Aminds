#!/usr/bin/env bash
#
# R0532 (ADR-0072 Amendment A1; specs/window_copy.md section 6) - THE CODE MUTANTS W1-W12, M-1..M-8.
#   W1-W4   the window declared one column narrower / one line shorter / the first line one later / the first column one later: run through
#           T-PICT-W (pict_window_run.sh with -DW_NP= etc.); each must DIFFER from HEAD on the titles (exit 1; the chains printed).
#   W5-W11  mutated copies of src/machine/am_bus.c compiled into test_window_copy (T-WIN): each must FAIL it.
#   W12     covered by the check's mutant P38 (mutate_window_check.sh); declared here.
#   M-1..M-8 mutated copies of freestanding.c run through run_memcpy.sh (host and alignment sanitizer): M-1, M-2, M-3, M-6 must FAIL;
#           M-4 and M-8 are EQUIVALENT mutants (must PASS: declared, not killed); M-5 and M-7 are declared (no output sees them: R19 (2) and the
#           image/sitting).
# An edit whose anchor is not found is an ERROR of the runner, never a pass. The repository is never modified.
#   usage: mutate_window_code.sh <repo-root> <changed-build-dir> <pict-base-build> <pict-base-tree> <pict-dir-with-HEAD-results> [nopict]
set -u
ROOT="$(cd "$1" && pwd)"; NB="$(cd "$2" && pwd)"; BB="$3"; BT="$4"; PD="$5"; NOPICT="${6:-}"
HERE="${ROOT}/releases/R0532_Window_Copy/tests/host"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/r0532_code.XXXXXX")"; trap 'rm -rf "$WORK"' EXIT
BAD=0; KILLED=0; TOTAL=0
die() { echo "ERROR (runner, not a pass): $*"; exit 2; }
edit() {   # <file> <old> <new> : the old text must occur exactly once
  OLD="$2" NEW="$3" perl -0777 -i -pe 'BEGIN { $o = $ENV{OLD}; $n = $ENV{NEW}; } $c = () = /\Q$o\E/g; die "anchor found $c time(s), want 1: $o\n" if $c != 1; s/\Q$o\E/$n/;' "$1" || die "anchor not matched in $1: $2"
}
ok_kill()  { TOTAL=$((TOTAL+1)); KILLED=$((KILLED+1)); echo "  killed   $1"; }
survived() { TOTAL=$((TOTAL+1)); BAD=1; echo "  SURVIVED $1"; }
echo "=== R0532: the code mutants W1-W12 and M-1..M-8 ==="
if [ "$NOPICT" != nopict ]; then
echo "--- W1-W4 through T-PICT-W (expected: DIFFERENT from HEAD)"
i=0
for m in "W1 window one column narrower|-DW_NP=639u" "W2 window one line shorter|-DW_NL=255u" "W3 first line one later (45, 255 lines)|-DW_L0=45u -DW_NL=255u" "W4 first column one later (259, 639)|-DW_P0=259u -DW_NP=639u"; do
  i=$((i+1)); lbl="${m%%|*}"; fl="${m#*|}"; d="$WORK/pict$i"; mkdir -p "$d"
  cp "$PD"/pict_head "$PD"/*.pict_head.* "$d"/ 2>/dev/null
  out="$(bash "$HERE/pict_window_run.sh" "$BB" "$BT" "$NB" "$d" $fl 2>&1)"; rc=$?
  diffs="$(printf '%s\n' "$out" | grep -o 'differing_flips=[0-9]*' | tr '\n' ' ')"
  if [ $rc -eq 1 ] && ! printf '%s\n' "$diffs" | grep -q 'differing_flips=0 .*differing_flips=0 .*differing_flips=0'; then ok_kill "$lbl: T-PICT-W differs ($diffs)"; else survived "$lbl: rc=$rc $diffs"; fi
done
fi
echo "--- W5-W11 through T-WIN (expected: FAIL)"
CC="gcc -std=gnu11 -O1 -I$ROOT/include -I$ROOT/src/machine -I$ROOT/src -I$HERE"
mkbus() { cp "$ROOT/src/machine/am_bus.c" "$WORK/am_bus_m.c"; }
runwin() {   # label ; runs T-WIN against $WORK/am_bus_m.c
  local lbl="$1"
  if ! $CC -DAM_BUS_C_PATH="\"$WORK/am_bus_m.c\"" -o "$WORK/twin" "$HERE/test_window_copy.c" "$NB/libaminds_machine.a" -lm 2>"$WORK/twin.err"; then die "$lbl: the mutant does not compile: $(head -3 "$WORK/twin.err")"; fi
  if "$WORK/twin" > "$WORK/twin.out" 2>&1; then survived "$lbl"; else ok_kill "$lbl ($(grep -c FAIL "$WORK/twin.out") failing checks)"; fi
}
mkbus; if ! $CC -DAM_BUS_C_PATH="\"$WORK/am_bus_m.c\"" -o "$WORK/twin" "$HERE/test_window_copy.c" "$NB/libaminds_machine.a" -lm 2>/dev/null || ! "$WORK/twin" >/dev/null 2>&1; then die "the unmutated copy does not pass T-WIN"; else echo "  as required  unmutated copy passes T-WIN"; fi
mkbus; edit "$WORK/am_bus_m.c" '            if (line->vpos < log->win_line0 ||
                (uint32_t)line->vpos >= (uint32_t)log->win_line0 + log->win_lines) {' '            if (0) {'; runwin "W5 the vertical test removed (every row gets its columns)"
mkbus; edit "$WORK/am_bus_m.c" 'end = 0u;                                 /* outside the declared lines: header-only, no colour */' 'return;'; runwin "W6 rows outside the lines not appended"
mkbus; edit "$WORK/am_bus_m.c" 'unsigned first = 0u, end = n;
        if (log->win_pers' 'unsigned first = 0u, end = 912u;
        if (log->win_pers'; runwin "W7 end not clamped to units"
mkbus; edit "$WORK/am_bus_m.c" '                if (first > end) first = end;             /* a short row: nothing to copy */' ''; runwin "W8 first > end not handled (a short row wraps)"
mkbus; edit "$WORK/am_bus_m.c" '    memset(log, 0, sizeof *log);
    bus->pres = log;' '    memset(log, 0, offsetof(am_present_log_t, win_line0));
    bus->pres = log;'; runwin "W9 the window not cleared by present_start"
mkbus; edit "$WORK/am_bus_m.c" 'if (log->draining || log->row_w != log->row_r) return AM_ERROR_INVALID_ARGUMENT;' 'if (log->row_w != log->row_r) return AM_ERROR_INVALID_ARGUMENT;'; runwin "W10a the setter accepts a call during a drain"
mkbus; edit "$WORK/am_bus_m.c" 'if (log->draining || log->row_w != log->row_r) return AM_ERROR_INVALID_ARGUMENT;' 'if (log->draining) return AM_ERROR_INVALID_ARGUMENT;'; runwin "W10b the setter accepts rows pending"
mkbus; edit "$WORK/am_bus_m.c" '(uint64_t)first_period + periods > 912u' '(uint64_t)first_period + periods > 1000u'; runwin "W10c the setter accepts periods over 912"
mkbus; edit "$WORK/am_bus_m.c" 'if (lines == 0u || periods == 0u ||' 'if (periods == 0u ||'; runwin "W10d the setter accepts zero lines"
mkbus; edit "$WORK/am_bus_m.c" '(uint64_t)first_line + lines > 65535u' '(uint16_t)(first_line + lines) > 65535u'; runwin "W11 first_line + lines computed in 16 bits"
echo "  declared W12 (the board declares the window with a literal one column short): killed by the check's R17 (e) (2), mutant P38 of mutate_window_check.sh"
echo "--- M-1..M-8 through T-MEMCPY (host and alignment sanitizer)"
FSO="$ROOT/src/hal/rpi4/freestanding.c"
mm() {   # label, expect (fail|pass), old, new
  cp "$FSO" "$WORK/fs_m.c"; edit "$WORK/fs_m.c" "$3" "$4"
  out="$(bash "$HERE/run_memcpy.sh" "$WORK/fs_m.c" "$WORK/mc" host ubsan 2>&1)"; rc=$?
  if [ "$2" = fail ]; then if [ $rc -ne 0 ]; then ok_kill "$1: $(printf '%s\n' "$out" | tr '\n' ' ' | cut -c1-230)"; else survived "$1"; fi
  else TOTAL=$((TOTAL+1)); if [ $rc -eq 0 ]; then echo "  declared equivalent  $1: passes, as stated ($(printf '%s\n' "$out" | tr '\n' ' ' | cut -c1-120))"; else BAD=1; echo "  UNEXPECTED $1: an equivalent mutant fails"; fi; fi
}
H8='            while ((((uintptr_t)(d + i)) & 7u) != 0u) {
                d[i] = s[i];
                i++;
            }
'
mm "M-1 the 8-byte tier's head loop omitted" fail "$H8" ''
mm "M-2 the 8-byte body's bound one byte too far" fail 'while (n - i >= 8u) {
                *(am_u64' 'while (n - i >= 1u) {
                *(am_u64'
mm "M-3 the tail one short" fail '    while (i < n) {
        d[i] = s[i];
        i++;
    }
    return dest;' '    while (i + 1u < n) {
        d[i] = s[i];
        i++;
    }
    return dest;'
mm "M-4 the threshold 16u changed to 8u" pass 'if (n >= 16u) {' 'if (n >= 8u) {'
mm "M-6 the tier mask wrong (x & 3u selecting the 8-byte tier)" fail 'if ((x & 7u) == 0u) {' 'if ((x & 3u) == 0u) {'
mm "M-8 the 4-byte loop's bound n - i >= 5u" pass 'while (n - i >= 4u) {' 'while (n - i >= 5u) {'
echo "  declared M-5 (may_alias removed): no output sees it; killed by the check's R19 (2), mutant P40"
echo "  declared M-7 (the sub-word cases of an LTO-inlined copy): not testable on the host (freestanding.c is its own object here, the board inlines it); the image sweep and the sitting"
echo
echo "R0532 code mutants: ${KILLED} killed of ${TOTAL} run (W1-W4, W5-W11 with W10a-d, M-1/2/3/6; M-4 and M-8 run as equivalents)"
if [ "$BAD" -eq 0 ]; then echo "ALL KILLED, the declared ones declared"; exit 0; fi
echo "FAILED: a mutant survived or an equivalent mutant failed"; exit 1
