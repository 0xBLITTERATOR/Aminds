#!/usr/bin/env bash
# R0460 (ADR-0057 D2; ADR-0008's boundary): every PMU system-register
# access lives in src/hal/rpi4/am_pmu_rpi4.c or in boot.S, and nowhere
# else — least of all in src/machine, which is platform-independent by
# construction.
#
# WHY SOURCE-LEVEL AND NOT ON THE IMAGE: under -flto an inlined
# am_pmu_rpi4_poll() leaves no symbol for an ELF-level check to attribute
# its mrs to; R0435 D3 already recorded LTO making three of
# check_rpi4_boot_image.sh's symbol checks vacuous. So this sweeps the
# sources, per translation unit, in the style of check_bus_discipline.sh.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PAT='pmccntr_el0|pmevcntr[0-9]_el0|pmevtyper[0-9]_el0|pmcntenset_el0|pmovsclr_el0|pmcr_el0|pmccfiltr_el0|pmceid[01]_el0|pmselr_el0|mdcr_el2'
ALLOWED="src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S"
FAIL=0
echo "=== Checking the PMU's registers are confined to the HAL (R0460, ADR-0057/ADR-0008) ==="
while IFS= read -r f; do
    rel="${f#${ROOT}/}"
    case " ${ALLOWED} " in *" ${rel} "*) continue;; esac
    # Comments stripped first, so prose about the PMU is not a violation.
    CODE=$(sed -e 's://.*$::' "${f}" | perl -0777 -pe 's{/\*.*?\*/}{}gs')
    N=$(printf '%s\n' "${CODE}" | LC_ALL=C /bin/grep -acEi "${PAT}" || true)
    if [ "${N}" -ne 0 ]; then
        echo "  [FAIL] ${rel} makes ${N} PMU register reference(s) - they belong in am_pmu_rpi4.c"
        FAIL=1
    fi
done < <(find "${ROOT}/src" "${ROOT}/include" -name '*.c' -o -name '*.h' -o -name '*.S')
if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] every PMU register access is in am_pmu_rpi4.c or boot.S"
fi
exit "${FAIL}"
