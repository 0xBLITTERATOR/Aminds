#!/usr/bin/env bash
# R0460 (ADR-0057 D2; ADR-0008's boundary): every PMU system-register
# access lives in src/hal/rpi4/am_pmu_rpi4.c, in boot.S or in smp_entry.S
# (R0535, ADR-0074 A-Q1: the secondaries' EL2 path mirrors boot.S's
# MDCR_EL2 clear), and nowhere else — least of all in src/machine, which is
# platform-independent by construction.
#
# WHY SOURCE-LEVEL AND NOT ON THE IMAGE: under -flto an inlined
# am_pmu_rpi4_poll() leaves no symbol for an ELF-level check to attribute
# its mrs to; R0435 D3 already recorded LTO making three of
# check_rpi4_boot_image.sh's symbol checks vacuous. So this sweeps the
# sources, per translation unit, in the style of check_bus_discipline.sh.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PAT='pmccntr_el0|pmevcntr[0-9]_el0|pmevtyper[0-9]_el0|pmcntenset_el0|pmovsclr_el0|pmcr_el0|pmccfiltr_el0|pmceid[01]_el0|pmselr_el0|mdcr_el2'
# R0535 (ADR-0074 A-Q1, Francesco 2026-10-09: "sì, aggiungi smp_entry.S alla
# whitelist"): smp_entry.S's step 10 repeats ADR-0057 D2.5's MDCR_EL2 clear on
# each released core (ADR-0074 D3), so it names mdcr_el2; the list grows openly.
# R0535 Gate 3 finding, decided by Francesco 2026-10-09 ("guardia: a"): smp_layout.h,
# smp_rpi4.h and smp_rpi4.c name mdcr_el2 only as a record field (SMP_E_MDCR_EL2,
# e_mdcr_el2) and as the [SMP] line's output token " mdcr_el2=" - never as a register
# access. They are allowed here, and tests/check_smp_release.sh R29 forbids any mrs/msr
# of a PMU register in those three files, so the confinement still holds.
ALLOWED="src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S src/hal/rpi4/smp_layout.h src/hal/rpi4/smp_rpi4.h src/hal/rpi4/smp_rpi4.c"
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
    echo "  [PASS] every PMU register access is in am_pmu_rpi4.c, boot.S or smp_entry.S"
fi
exit "${FAIL}"
