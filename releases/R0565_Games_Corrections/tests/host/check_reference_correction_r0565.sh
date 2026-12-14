#!/usr/bin/env bash
# R0565 T-REFGUARD (spec I, reference_correction_plan.md section 2 item 8; ADR-0023 A1's base-plus-patch procedure): the Frozen
# Reference's EIGHTH correction, reference/corrections/R0565_games_corrections.patch (the seven rules A-G of ADR-0031 A3, ADR-0022 A2,
# ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040 A1 / ADR-0025 A1, RATIFIED 2026-11-22). R0563's harness
# (releases/R0563_Eon_Interrupt_Sampling/tests/host/check_reference_correction_r0563.sh) extended to the eighth patch, in this release's own
# file. It asserts:
#   - tests/check_reference_frozen.sh passes on the tree (eight patches) and FAILS on each tampered copy: a byte in reference/src, the
#     eighth patch deleted, edited (a trailing line; the 16 changed to 15), an extra file, the README row's hash changed, the row removed,
#     a stale row added, a ninth patch without a row, the patch + manifest + tree changed together consistently with the README untouched;
#   - strict application: the eighth patch is REFUSED against a base (the named commit plus the seven) with one context line altered,
#     ACCEPTED against the unaltered base, and base + eight = reference/ exactly; GNU patch --fuzz=0 likewise, no .orig/.rej;
#   - it touches exactly the thirteen files of the plan, under a/src/machine and a/include/aminds only;
#   - each rule's signature line is present in reference/ (the DSKLEN clear, the 16, the $1FFFFF row and the mask, the clamped-stop
#     clause, ae_consumed_bytes, the vector-9 cell and the trace clause, the >= wrap and the kept LOF);
#   - the twin check (spec J item 7, check_r0565_twins.sh) holds.
# Nothing in the repository is modified: every tamper is made in a mktemp -d copy and removed on exit.
# [R0580 (ADR-0023 A1 procedure; specs/right_edge.txt RE-12.4, the ninth correction, ADR-0037 A3 RATIFIED by Francesco 2026-12-04, "a: ratifico
#  (Recommended)"): amended where it lives - the guard now counts nine corrections, and the two "base + patches == reference/" facts
#  (git apply and GNU patch) apply R0580_right_edge.patch after the eighth; the eighth patch's own checks (refused with an altered
#  context line, accepted against base + seven, its files, its signatures) are unchanged.]
# [R0584 (ADR-0061 A4, ADR-0016 A2, ADR-0034 A4; the tenth correction, RATIFIED by Francesco 2026-12-10): amended where it lives - the guard now counts ten
#  corrections (R0584: was nine) and the two "base + patches == reference/" facts apply R0584_games_campaign_corrections.patch after R0580's]
# [R0585 (ADR-0027 A2, CC-50; the eleventh correction, RATIFIED by Francesco 2026-12-10): amended where it lives - the guard now counts eleven
#  corrections (R0585: was ten) and every "base + patches" fact applies R0585_copper_skip_halt.patch after R0584's]
# [R0586 (ADR-0035 A1, CC-51; the twelfth correction, RATIFIED by Francesco 2026-12-12): amended where it lives - the guard now counts twelve
#  corrections (R0586: was eleven) and every "base + patches" fact applies R0586_cpu_prefetch_queue.patch after R0585's]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }

NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' reference/README.md | head -1)
PREV="reference/corrections/R0530_level_latch.patch reference/corrections/R0531_last_sector.patch reference/corrections/R0549_blitter_idle.patch reference/corrections/R0551_scroll_delayed_load.patch reference/corrections/R0556_spooky_pictures.patch reference/corrections/R0557_sprite_control_line.patch reference/corrections/R0563_register_write_latency.patch"
P8=reference/corrections/R0565_games_corrections.patch
for p in $PREV $P8; do [ -f "$p" ] || { echo "check_reference_correction_r0565: missing $p"; exit 2; }; done
S=$(mktemp -d)
trap 'rm -rf "$S"' EXIT

if bash tests/check_reference_frozen.sh >"$S/pristine.log" 2>&1; then ok "the guard passes on the tree as it is, thirteen patches (R0591: was twelve; R0586: was eleven; R0585: was ten; R0584: was nine; R0580: was eight) ($(tail -1 "$S/pristine.log" | cut -c1-120))"; else bad "the guard FAILS on the tree as it is: $(tail -3 "$S/pristine.log")"; fi
grep -q "plus 13 correction" "$S/pristine.log" && ok "the guard counted thirteen corrections (R0591: was twelve; R0586: was eleven; R0585: was ten; R0584: was nine; R0580: was eight)" || bad "the guard did not report thirteen corrections"

fresh() { rm -rf "$S/w"; mkdir -p "$S/w/tests"; cp tests/check_reference_frozen.sh "$S/w/tests/"; cp -r reference "$S/w/reference"; }
guard() { ( cd "$S/w" && GIT_DIR="$ROOT/.git" bash tests/check_reference_frozen.sh ) >"$S/w.log" 2>&1; }
must_fail() { if guard; then bad "$1: the guard PASSED a tampered copy"; else ok "$1: the guard fails ($(head -1 "$S/w.log" | cut -c1-90))"; fi; }
regen_manifest() { ( cd "$S/w/reference" && find corrections src include -type f | LC_ALL=C sort | while read -r f; do sha256sum "$f"; done > MANIFEST.sha256 ); }
base_seven() {   # $1 = a directory: the named commit plus the seven earlier patches, applied strictly in file-name order
    rm -rf "$1"; mkdir -p "$1"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$1"
    ( cd "$1" && for p in $PREV; do env -u GIT_DIR git apply "$ROOT/$p" || exit 1; done )
}

fresh; guard && ok "the guard passes on an untampered scratch copy (the harness is sound)" || bad "the guard fails on an untampered scratch copy: $(head -2 "$S/w.log")"
fresh; printf '/* tamper */\n' >> "$S/w/reference/src/machine/am_cia.c";                                    must_fail "one byte-level change in reference/src/machine/am_cia.c"
fresh; rm "$S/w/$P8";                                                                                         must_fail "the eighth patch deleted"
fresh; printf '\n' >> "$S/w/$P8";                                                                             must_fail "the eighth patch edited (a trailing line)"
fresh; sed -i 's/AM_CIA_SDR_OUT_UNDERFLOWS 16u/AM_CIA_SDR_OUT_UNDERFLOWS 15u/' "$S/w/$P8"; grep -q "AM_CIA_SDR_OUT_UNDERFLOWS 15u" "$S/w/$P8" || bad "the constant tamper did not apply (vacuous)"; must_fail "the eighth patch edited (the 16 changed to 15)"
fresh; printf 'int stray;\n' > "$S/w/reference/src/machine/stray.c";                                          must_fail "an extra file under reference/src"
fresh; sed -i 's/^\(| `corrections\/R0565_games_corrections.patch` | `\)[0-9a-f]\{4\}/\10000/' "$S/w/reference/README.md"; must_fail "the README's row for the eighth patch: its hash changed"
fresh; sed -i '/^| `corrections\/R0565_games_corrections.patch`/d' "$S/w/reference/README.md";                must_fail "the README's row for the eighth patch removed"
fresh; sed -i '/^| `corrections\/R0565_games_corrections.patch`/a | `corrections/R9999_stale.patch` | `'"$(printf '%064d' 0)"'` | R9999 | none |' "$S/w/reference/README.md"; must_fail "a stale README row added"
fresh; printf -- '--- a/src/machine/am_cia.c\n+++ b/src/machine/am_cia.c\n' > "$S/w/reference/corrections/R9998_extra.patch"; regen_manifest; must_fail "an extra patch added without a README row (manifest regenerated; R0580: the tenth, was the ninth)"

# the eighth patch, the manifest and reference/ changed together and consistently, the README untouched
fresh
base_seven "$S/base" || bad "the seven earlier patches do not apply to the named commit"
printf '/* tamper, consistent */\n' >> "$S/w/reference/src/machine/am_cia.c"
( cd "$S" && rm -rf a b && mkdir -p a b && cp -r base/src a/src && cp -r base/include a/include && cp -r w/reference/src b/src && cp -r w/reference/include b/include \
  && { diff -ruN a b | sed -E 's#^(\+\+\+|---) ([ab]/[^\t]*)\t.*$#\1 \2#'; } > w/reference/corrections/R0565_games_corrections.patch )
regen_manifest
must_fail "the eighth patch, the manifest and reference/ changed together and consistently (README untouched)"

# strict application
base_seven "$S/strict" || bad "the seven earlier patches do not apply to the named commit"
python3 -I - "$ROOT/$P8" "$S/strict" <<'PY'
import sys
patch, base = sys.argv[1], sys.argv[2]
cur, done = None, False
for l in open(patch, encoding='utf-8').read().split('\n'):
    if l.startswith('+++ b/'):
        cur = l[6:]
    elif l.startswith(' ') and len(l.strip()) > 8 and cur and not done:
        f = base + '/' + cur
        t = open(f, encoding='utf-8').read()
        if t.count(l[1:] + '\n') == 1:
            open(f, 'w', encoding='utf-8').write(t.replace(l[1:] + '\n', l[1:] + ' /* altered */\n'))
            print('altered one context line in ' + cur)
            done = True
sys.exit(0 if done else 1)
PY
[ $? = 0 ] && ok "one context line of the eighth patch's hunk was altered in the base copy" || bad "could not alter a context line (the strict-application case is vacuous)"
if ( cd "$S/strict" && env -u GIT_DIR git apply --check "$ROOT/$P8" ) >/dev/null 2>&1; then
    bad "strict application: the eighth patch applied to a base with an altered context line"
else
    ok "strict application: the eighth patch is REFUSED against a base copy with one context line altered"
fi
base_seven "$S/strict2" && ( cd "$S/strict2" && env -u GIT_DIR git apply --check "$ROOT/$P8" ) >/dev/null 2>&1 \
    && ok "...and is accepted against the unaltered base plus the seven (the control)" || bad "the eighth patch is refused by the unaltered base plus the seven"
( cd "$S/strict2" && env -u GIT_DIR git apply "$ROOT/$P8" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0580_right_edge.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0584_games_campaign_corrections.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0585_copper_skip_halt.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0586_cpu_prefetch_queue.patch" && env -u GIT_DIR git apply "$ROOT/reference/corrections/R0591_custom_mirror.patch" && diff -r src "$ROOT/reference/src" && diff -r include "$ROOT/reference/include" ) >/dev/null 2>&1 \
    && ok "base + the eight patches + R0580's ninth gives reference/src and reference/include exactly" || bad "base + the nine patches differs from the Reference"
rm -rf "$S/gnu"; mkdir -p "$S/gnu"; git archive "$NAMED" src/machine include/aminds | tar -x -C "$S/gnu"
( cd "$S/gnu" && for p in $PREV $P8 reference/corrections/R0580_right_edge.patch reference/corrections/R0584_games_campaign_corrections.patch reference/corrections/R0585_copper_skip_halt.patch reference/corrections/R0586_cpu_prefetch_queue.patch reference/corrections/R0591_custom_mirror.patch; do patch -s -p1 --fuzz=0 < "$ROOT/$p" || exit 1; done; [ -z "$(find . -name '*.orig' -o -name '*.rej')" ] \
  && diff -r src "$ROOT/reference/src" && diff -r include "$ROOT/reference/include" ) >/dev/null 2>&1 \
    && ok "GNU patch -p1 --fuzz=0 applies the eight and R0580's ninth in order, leaves no .orig or .rej, and gives the Reference exactly" || bad "GNU patch --fuzz=0 does not reproduce the Reference cleanly"

# the thirteen files, and only the two trees
files=$(sed -n 's#^+++ b/##p' "$P8" | LC_ALL=C sort | tr '\n' ' ')
want="include/aminds/am_bus.h include/aminds/am_chipset.h include/aminds/am_cia.h include/aminds/am_cpu.h include/aminds/am_memory.h include/aminds/am_timing.h src/machine/am_bus.c src/machine/am_chipset.c src/machine/am_cia.c src/machine/am_cpu.c src/machine/am_machine.c src/machine/am_memory.c src/machine/am_timing.c "
[ "$files" = "$want" ] && ok "the patch touches exactly the thirteen files of the plan" || bad "the patch touches: $files"
grep -E '^(\+\+\+|---) ' "$P8" | grep -vqE '^(\+\+\+ b|--- a)/(src/machine|include/aminds)/' && bad "a path outside a/src/machine and a/include/aminds" || ok "every path is under src/machine or include/aminds"
echo "  (hunks: $(grep -c '^@@' "$P8"))"

# each rule's signature line in the Reference
sig() { grep -qF -- "$2" "reference/$1" && ok "signature in reference/$1: $2" || bad "signature MISSING in reference/$1: $2"; }
sig src/machine/am_chipset.c 'chipset->dsk_synced = 0u;   /* R0565 (ADR-0031 A3, CC-42)'
sig include/aminds/am_cia.h  '#define AM_CIA_SDR_OUT_UNDERFLOWS 16u'
sig src/machine/am_cia.c     'cia->sdr_out_left = AM_CIA_SDR_OUT_UNDERFLOWS;'
sig src/machine/am_memory.c  '{ 0x000000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED },'
sig src/machine/am_memory.c  'r.offset &= (AM_MEMORY_CHIP_SIZE - 1u);'
sig src/machine/am_chipset.c '|| clamped_stop == AM_CHIPSET_DDF_MAX)) {'
sig src/machine/am_cpu.c     'static uint32_t ae_consumed_bytes(uint16_t op, uint8_t is_write)'
sig src/machine/am_cpu.c     'out_cell->n = 34u; out_cell->r = 4u; out_cell->w = 3u; /* Trace, Table 8-14'
sig src/machine/am_machine.c 'status = am_cpu_take_trace(&machine->cpu, &machine->memory);'
sig src/machine/am_timing.c  'if (timing->vpos >= frame_line_count(timing)) {'
sig src/machine/am_timing.c  'timing->lof = (uint8_t)(timing->lof ^ 1u);   /* C-IL2; C-IL3 re-decided: kept */'

bash "$ROOT/releases/R0565_Games_Corrections/tests/host/check_r0565_twins.sh" >"$S/twins.log" 2>&1 && ok "the twin check holds ($(tail -1 "$S/twins.log"))" || { bad "the twin check FAILS"; cat "$S/twins.log"; }

if [ $fail = 0 ]; then echo "check_reference_correction_r0565: PASS"; else echo "check_reference_correction_r0565: FAIL"; fi
exit $fail
