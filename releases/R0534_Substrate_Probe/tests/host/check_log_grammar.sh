#!/usr/bin/env bash
# R0534 (specs/substrate_probe.md 7 step 3, 8 A9; invariant I7) - THE CAPTURE-GRAMMAR CHECK.  It must pass on a capture BEFORE the capture
# is committed: every line the probe printed ("[SUBSTRATE] ...") matches the grammar of section 3.1; there is no `mem` line; no line anywhere
# carries a run of eight or more 8-digit hexadecimal words (the shape of a dump); the digest windows, when present, are the fifteen of
# section 2.3 in order, each once.  A capture that ends at a marker (a hang) passes if every line it has is in the grammar and in order.
#
# Usage: bash check_log_grammar.sh <capture-file>      exit 0 pass, 1 grammar failure, 2 usage
set -u
F="${1:-}"
[ -f "${F}" ] || { echo "usage: $0 <capture-file>"; exit 2; }
H16='0x[0-9A-F]{16}'; H8='0x[0-9A-F]{8}'
P='^\[SUBSTRATE\] '
declare -a RE=(
  "${P}R0534 probe: core 0, entry EL=[0-9]+, read-only\$"
  "${P}step (id|el2|cache|mem)\$"
  "${P}id: midr=${H16} mpidr=${H16} cntfrq=[0-9]+\$"
  "${P}el2: sctlr=${H16} hcr=${H16} actlr=${H16}\$"
  "${P}el2: not read \(entry EL=[0-9]+\)\$"
  "${P}cache: clidr=${H16} l1d=${H8} l1i=${H8} l2=${H8} kib=[0-9]+/[0-9]+/[0-9]+\$"
  "${P}spin: d8=${H16} e0=${H16} e8=${H16} f0=${H16}\$"
  "${P}fw: f8=${H8} fc=${H8}\$"
  "${P}reading (GICD|GICC) at ${H8} - the output stops here if the window did not answer\$"
  "${P}reading (CPTR_EL2|CPACR_EL1) - the output stops here if the read trapped to EL3 \(R-PROBE-TCPAC\)\$"
  "${P}reading (CBAR_EL1|CPUECTLR_EL1|CPUACTLR_EL1|L2CTLR_EL1) - the output stops here if the read trapped \(R-PROBE-TRAP\)\$"
  "${P}gicd: ctlr=${H8} typer=${H8} iidr=${H8}\$"
  "${P}gicc: ctlr=${H8} pmr=${H8} iidr=${H8}\$"
  "${P}cptr_el2=${H8}\$"
  "${P}cptr_el2: not read \(entry EL=[0-9]+\)\$"
  "${P}cpacr_el1=${H8}\$"
  "${P}cbar_el1=${H16}\$"
  "${P}cpuectlr=${H16}\$"
  "${P}cpuactlr=${H16}\$"
  "${P}l2ctlr=${H8}\$"
  "${P}cpu: not read \(entry EL=[0-9]+\)\$"
  "${P}skipped: (GICD|GICC|CPTR_EL2|CPACR_EL1|CBAR_EL1|CPUECTLR_EL1|CPUACTLR_EL1|L2CTLR_EL1) \(build option\)\$"
  "${P}done\$"
)
WINS=(000 020 040 060 080 0A0 0C0 100 120 140 160 180 1A0 1C0 1E0)
FAIL=0; NPROBE=0; NDIG=0; DONE=0; N=0
while IFS= read -r line || [ -n "${line}" ]; do
    N=$((N+1)); line="${line%$'\r'}"
    # no dump-shaped run anywhere (eight 8-digit words in a row, with or without 0x)
    if [[ "${line}" =~ ((0x)?[0-9A-Fa-f]{8}[\ :,]+){7}(0x)?[0-9A-Fa-f]{8} ]]; then
        echo "  [FAIL] line ${N}: a run of eight hexadecimal words (the shape of a dump): ${line:0:70}"; FAIL=1
    fi
    [[ "${line}" == "[SUBSTRATE] "* ]] || continue
    NPROBE=$((NPROBE+1))
    if [[ "${line}" =~ ^\[SUBSTRATE\]\ mem ]]; then echo "  [FAIL] line ${N}: a 'mem' line (I7): ${line:0:70}"; FAIL=1; continue; fi
    if [[ "${line}" =~ ^\[SUBSTRATE\]\ dig\ ([0-9A-F]{3})\ \+([0-9]+):\ ${H16}$ ]]; then
        lab="${BASH_REMATCH[1]}"; len="${BASH_REMATCH[2]}"
        want="${WINS[$NDIG]:-}"; wlen=32; [ "${want}" = 0C0 ] && wlen=24
        if [ "${lab}" != "${want}" ] || [ "${len}" != "${wlen}" ]; then
            echo "  [FAIL] line ${N}: dig window '${lab} +${len}' where '${want:-none} +${wlen}' is the next of the fifteen"; FAIL=1
        fi
        NDIG=$((NDIG+1)); continue
    fi
    ok=0
    for r in "${RE[@]}"; do [[ "${line}" =~ ${r} ]] && { ok=1; break; }; done
    if [ "${ok}" -eq 0 ]; then echo "  [FAIL] line ${N}: not in the grammar (specs/substrate_probe.md 3.1): ${line:0:90}"; FAIL=1; fi
    [[ "${line}" == "[SUBSTRATE] done" ]] && DONE=1
done < "${F}"
if [ "${DONE}" -eq 1 ] && [ "${NDIG}" -ne 15 ]; then echo "  [FAIL] the probe finished (done) with ${NDIG} dig lines, not 15"; FAIL=1; fi
if [ "${NDIG}" -gt 15 ]; then echo "  [FAIL] more than fifteen dig lines (${NDIG})"; FAIL=1; fi
if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] ${NPROBE} probe line(s) in the grammar; ${NDIG} dig line(s); no mem line; no dump-shaped line$([ "${DONE}" -eq 1 ] && echo '; complete' || echo '; ends before done')"
fi
exit "${FAIL}"
