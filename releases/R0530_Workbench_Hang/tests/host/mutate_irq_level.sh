#!/usr/bin/env bash
# R0530 (spec section 3.7 and L12): the CONTROLS and the MUTANTS, on scratch copies of the tree - never the repository.
#   mutate_irq_level.sh <work-dir> [id ...]     ids: CTL-UNCHANGED CTL-NEXTCCK ML0 ML1 ... ML13 (default: all)
# Each variant is built by build_variant.sh from a scratch copy of src/, include/, reference/ (and tests/ for the text check's tree
# root) and run: the six dual-tree suites, the frozen test_machine_interrupts, and check_level_latch_text.sh on the copy.
#   ML0  - the unedited copy: the CONTROL; every suite must pass.
#   CTL-UNCHANGED - HEAD's sources (before R0530): L2, L4, L6, L13, L14, T-CHAIN and T-COP must fail (L12 (i)).
#   CTL-NEXTCCK   - HEAD + docs/gate1_scratch/x_level_next_cck.patch (the re-set only at the next colour clock's block): L2, L4, L13, L14
#                   and T-COP must fail (L12 (ii)).
# Output: one line per variant, "<id>: killed by <suites that failed>" or "SURVIVED"; the exit status is 1 if a mutant survives that
# the table below does not name as equivalent, or if a named killer did not fail.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
W="${1:?work dir}"; shift
mkdir -p "$W"
IDS=("$@"); [ ${#IDS[@]} -eq 0 ] && IDS=(ML0 CTL-UNCHANGED CTL-NEXTCCK ML1 ML2 ML3 ML4 ML5 ML6 ML7 ML8 ML9 ML10 ML11 ML12 ML13)

# the suites that must fail for each variant (the table of section 3.7, with the suites each failing case belongs to)
declare -A MUST
MUST[ML0]=""
MUST[CTL-UNCHANGED]="level level_ref chain chain_ref copper copper_ref"
MUST[CTL-NEXTCCK]="level level_ref copper copper_ref"
MUST[ML1]="level text"                     # both tick conditions back to the edge (new machine): killed by L15 (see the notes: L2/L4/L6/T-CHAIN cannot tell it)
MUST[ML2]="level_ref text"                 # the same in the Reference
MUST[ML3]="level text"                     # EXTER only reverted (machine)
MUST[ML4]="level text"                     # PORTS only reverted (machine)
MUST[ML5]="level text"                     # the line test dropped
MUST[ML6]="level interrupts"               # the bit cleared when the line releases
MUST[ML7]="level level_ref"                # changed = 1 dropped (machine; the ref twin is not part of this variant, so only level)
MUST[ML8]="level text"                     # the set gated on INTENA
MUST[ML9]="level text"                     # irq_prev_* assignment dropped
MUST[ML10]="text"                          # the two trees differ
MUST[ML11]="level copper text"       # the write-path re-set removed (machine)
MUST[ML12]="level_ref copper_ref text"     # the write-path re-set removed (Reference only)
MUST[ML13]="level text"                    # the EXTER write-path re-set dropped (machine)
MUST[ML7]="level"

make_tree() {   # <dest> <source: work|head>
    rm -rf "$1"; mkdir -p "$1"
    if [ "$2" = head ]; then
        # RETARGETED at R0527's Gate 4 (2026-10-06): "head" means the sources BEFORE
        # R0530, which `HEAD` stopped being once R0530 was committed (3ebcf283).
        # 0e7d972f is R0530's ratification commit, whose src/include/reference are
        # the pre-R0530 ones. Override with R0530_BASE. No assertion changes.
        ( cd "$REPO" && git archive "${R0530_BASE:-0e7d972f}" src include reference ) | tar -x -C "$1"
    else
        cp -r "$REPO/src" "$REPO/include" "$REPO/reference" "$1/"
    fi
    mkdir -p "$1/releases"; ln -s "$REPO/releases/R0530_Workbench_Hang" "$1/releases/R0530_Workbench_Hang" 2>/dev/null || true
}

mutate() {   # <root> <id>  -> python edits; exit 3 if a pattern is missing (the mutant would be vacuous)
python3 - "$1" "$2" <<'PY'
import sys
root, mid = sys.argv[1], sys.argv[2]
NEWF, REFF = root + '/src/machine/am_chipset.c', root + '/reference/src/machine/am_chipset.c'
PC = "chipset->cia_a.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_PORTS) == 0u"
EC = "chipset->cia_b.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_EXTER) == 0u"
PE = "chipset->cia_a.irq_line != 0u && chipset->irq_prev_a == 0u"
EE = "chipset->cia_b.irq_line != 0u && chipset->irq_prev_b == 0u"
WRITE = ("    if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ) {\n"
         "        if (chipset->cia_a.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS); }\n"
         "        if (chipset->cia_b.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER); }\n"
         "    }\n")
WRITE_NO_EXTER = ("    if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ) {\n"
         "        if (chipset->cia_a.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS); }\n"
         "    }\n")
SETP = "            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS);\n            changed = 1;\n"
SETE = "            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER);\n            changed = 1;\n"
def edit(path, pairs):
    t = open(path, encoding='utf-8').read()
    for a, b in pairs:
        if t.count(a) != 1:
            print("PATTERN MISSING or not unique (%d): %s" % (t.count(a), a[:70])); sys.exit(3)
        t = t.replace(a, b)
    open(path, 'w', encoding='utf-8').write(t)
if mid == 'ML0': pass
elif mid == 'ML1': edit(NEWF, [(PC, PE), (EC, EE)])
elif mid == 'ML2': edit(REFF, [(PC, PE), (EC, EE)])
elif mid == 'ML3': edit(NEWF, [(EC, EE)])
elif mid == 'ML4': edit(NEWF, [(PC, PE)])
elif mid == 'ML5': edit(NEWF, [(PC, "(chipset->intreq & AM_CHIPSET_INT_PORTS) == 0u"), (EC, "(chipset->intreq & AM_CHIPSET_INT_EXTER) == 0u")])
elif mid == 'ML6': edit(NEWF, [("        chipset->irq_prev_a = chipset->cia_a.irq_line;\n",
        "        if (chipset->cia_a.irq_line == 0u && (chipset->intreq & AM_CHIPSET_INT_PORTS) != 0u) { chipset->intreq = (uint16_t)(chipset->intreq & (uint16_t)~AM_CHIPSET_INT_PORTS); changed = 1; }\n"
        "        chipset->irq_prev_a = chipset->cia_a.irq_line;\n")])
elif mid == 'ML7': edit(NEWF, [(SETP, SETP.replace("            changed = 1;\n", "")), (SETE, SETE.replace("            changed = 1;\n", ""))])
elif mid == 'ML8': edit(NEWF, [(PC, PC + " && (chipset->intena & AM_CHIPSET_INT_PORTS) != 0u"), (EC, EC + " && (chipset->intena & AM_CHIPSET_INT_EXTER) != 0u")])
elif mid == 'ML9': edit(NEWF, [("        chipset->irq_prev_a = chipset->cia_a.irq_line;\n", ""), ("        chipset->irq_prev_b = chipset->cia_b.irq_line;\n", "")])
elif mid == 'ML10': edit(REFF, [("the bit is set. The board wiring", "the bit gets set. The board wiring")]) if False else edit(REFF, [("clear, the bit is set. The board wiring", "clear, the bit is SET. The board wiring")])
elif mid == 'ML11': edit(NEWF, [(WRITE, "")])
elif mid == 'ML12': edit(REFF, [(WRITE, "")])
elif mid == 'ML13': edit(NEWF, [(WRITE, WRITE_NO_EXTER)])
else:
    print("unknown id " + mid); sys.exit(2)
PY
}

run_suites() {  # <root> <out> -> prints the failing suites, space separated
    local root="$1" out="$2" fails="" s
    bash "$HERE/build_variant.sh" "$root" "$out" > "$out.build.log" 2>&1 || { echo "BUILD-FAILED"; return; }
    for s in level level_ref chain chain_ref copper copper_ref interrupts; do
        if ! timeout 600 "$out/$s" > "$out.$s.log" 2>&1; then fails="$fails $s"; fi
    done
    if ! bash "$HERE/check_level_latch_text.sh" "$root" > "$out.text.log" 2>&1; then fails="$fails text"; fi
    echo "${fails# }"
}

rc=0
for id in "${IDS[@]}"; do
    d="$W/$id"; rm -rf "$d"; mkdir -p "$d"
    case "$id" in
        CTL-UNCHANGED) make_tree "$d/tree" head ;;
        CTL-NEXTCCK)   make_tree "$d/tree" head
                       ( cd "$d/tree" && patch -p0 --fuzz=0 -s < "$HERE/../../docs/gate1_scratch/x_level_next_cck.patch" ) || { echo "$id: the control patch did not apply"; rc=1; continue; } ;;
        *)             make_tree "$d/tree" work
                       mutate "$d/tree" "$id"; m=$?
                       [ $m = 0 ] || { echo "$id: the mutation did not apply (rc $m): a vacuous mutant"; rc=1; continue; } ;;
    esac
    failed="$(run_suites "$d/tree" "$d/out")"
    if [ "$failed" = "BUILD-FAILED" ]; then echo "$id: BUILD FAILED (see $d/out.build.log)"; rc=1; continue; fi
    need="${MUST[$id]-}"
    missing=""
    for n in $need; do case " $failed " in *" $n "*) ;; *) missing="$missing $n";; esac; done
    if [ "$id" = ML0 ]; then
        if [ -z "$failed" ]; then echo "ML0 (the unedited copy, the control): PASS - every suite passes"; else echo "ML0 (the control): FAIL - failing:$failed"; rc=1; fi
    elif [ -z "$failed" ]; then
        echo "$id: SURVIVED - no suite failed"; rc=1
    elif [ -n "$missing" ]; then
        echo "$id: killed by [$failed] but the named killer(s) did NOT fail:$missing"; rc=1
    else
        echo "$id: KILLED by [$failed] (named: $need)"
    fi
done
exit $rc
