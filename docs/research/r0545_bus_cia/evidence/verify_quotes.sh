#!/usr/bin/env bash
#
# R0545 research - verify_quotes.sh. Every sentence this research quotes from another document is listed here with the
# file it comes from, and grepped as a FIXED STRING (no regular expression, so a quotation cannot match by accident).
# The form of R0544's docs/sources/verify_quotes.sh. Run from the repository root:
#     bash docs/research/r0545_bus_cia/evidence/verify_quotes.sh
# Exit 0 and "ALL QUOTATIONS PRESENT" when every one is found; otherwise each missing one is printed and the exit is 1.
set -u
cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." || exit 2
n=0; bad=0
chk() { # file, fixed string
    n=$((n + 1))
    if [ ! -f "$1" ]; then echo "MISSING FILE: $1"; bad=$((bad + 1)); return; fi
    if ! grep -qF -- "$2" "$1"; then echo "NOT FOUND in $1: $2"; bad=$((bad + 1)); fi
}
M=Aminds_Development_Manifest_v2.1.md
chk $M 'Determinism at the **colour-clock** level is **not required by this contract**: what it fixes is the published state at every barrier.'
chk $M "a release that reorders the bus process's internal work must pass the Oracle exactly and should also compare the per-cycle bus trace (ADR-0064 D5)"
chk $M 'may be reordered by a release the Oracle passes'
chk $M 'Colour clocks remain the unit in which horizontal positions are expressed and the unit in which the bus process interleaves its own members; across processes nothing is interleaved below the line.'
chk $M 'Within a line the **bus process** executes the line colour clock by colour clock, as the Frozen Reference'"'"'s bus loop does'
chk $M 'see one another at their exact colour clocks, as on the hardware, so no estimate exists among them'
chk $M 'it reads its CIA timers exactly'
chk $M "Nothing else: the 68000's cycle position, the Copper, the Blitter, Agnus's arbitration, the audio and disk DMA, the drive, the serial port, the CIAs and the beam are the Reference's."
chk $M "Under v2.1 the machine's stated error bound is zero"
chk $M 'Scanline determinism is a constraint, not a priority that performance may trade against'
chk $M 'No cross-core wait inside a line.'
chk $M "the multicore headroom is bounded by the bus process's share of the line"
chk $M '3. **Performance**'
chk $M '## 7.3 Priority Order in Decision Making'
R=Aminds_Strategic_Roadmap_v2.1.md
chk $R 'the speedup is measured **in board units** against the Frozen Reference baseline — never as a host share converted.'
chk $R '- may fail;'
chk $R '- may be discarded.'
chk $R 'Research produces knowledge. Releases produce permanent engineering artifacts.'
chk $R '**Integer NEON where it pays**'
chk $R "the machine's capacity above real time, unpaced"
G=releases/R0544_Cores_Acceptance/docs/gate0_research.md
chk $G '**The speed-up that remains is inside the bus process** (75.5 k of 80.6 k).'
chk $G "the bus process (68000, Copper, Blitter, DMA, drive, CIAs) | 59-75 k (\`B̄\` 75,521 at the heaviest phase, \`t\` = 195)"
chk $G 'neither `ratio` nor cycles per field can exceed the bar'
P=PLATFORM_INPUT_MILESTONE_STATE.md
chk $P "at \`-O3\` the participants' symbols **do not exist**"
chk $P '*"non ratifico, respingo tutte le ADR e le ultime due release"*'
chk $P '**ABANDONED 2026-09-29**'
chk docs/research/optimisation_milestone_proposal.md 'Every release below is a removal, not a deferral.'
chk docs/research/2026-09-21_performance_evaluation.md 'The cost is per-colour-clock bookkeeping in'
chk research/PGO_Layout/findings.md 'PGO is ~4-6% SLOWER'
chk releases/R0460_Image_Layout_Policy/R0460_Image_Layout_Policy.md 'One build flag costs **6.90 %**'
chk releases/R0460_Image_Layout_Policy/R0460_Image_Layout_Policy.md 'So the mechanism is the **relative** placement of hot code'
chk research/Platform_Output_Cost/pmu_profile.md '| cia:Etick | 20.00 | 30.7 | 20.5 | 1.83% | not idle |'
chk research/Platform_Output_Cost/pmu_profile.md '| cia:noE | 80.00 | 0.5 | 0.3 | 0.12% | idle (A) |'
chk research/Platform_Output_Cost/pmu_profile.md '| aud:1ch | 99.99 | 27.1 | 18.1 | 8.09% | not idle |'
chk research/Platform_Output_Cost/pmu_profile.md '- **A (strictly idle, summed) = 6.01% of the real run.**'
chk releases/R0485_Temporal_Model_Inventory/R0485_Temporal_Model_Inventory.md 'the 68000 side is at most 10.5 % of'
chk src/machine/am_chipset.c 'So this performs the SAME decrement at the SAME colour clock'
chk src/machine/am_chipset.c '(void)am_cia_e_tick(&chipset->cia_a);'
chk src/machine/am_chipset.c 'AM_ENGINE_PROF_BEGIN(CIA, (timing->cck % AM_TIMING_E_PERIOD_CCK == 0u) ? 1u : 0u)'
chk src/machine/am_bus.c 'if (bus->timing->cck == am_drive_next_boundary_cck(bus->drive)) {'
chk include/aminds/am_timing.h '#define AM_TIMING_E_PERIOD_CCK           5u'
chk docs/adr/0041-audio-quiescence-gate.md '# ADR-0041 — The audio quiescence gate'
chk docs/adr/0061-drive-and-medium.md '## Amendment A1 (R0467) — event-sampled pins and a scheduled word boundary'
chk tests/check_hash_coverage.sh 'EVERY FIELD HASHED OR EXCLUDED BY NAME'
chk COMPONENTS_ON_CORES_MILESTONE_STATE.md '`T <= 96,450` cycles with `throttled` = 0'
chk src/machine/am_chipset.c 'it changes NOTHING observable'
chk src/machine/am_chipset.c 'why no ADR moves'
chk docs/research/optimisation_milestone_proposal.md 'every word is real work'
chk docs/research/optimisation_milestone_proposal.md 'Class A — historically constrained'
chk COMPONENTS_ON_CORES_MILESTONE_STATE.md 'R-DN6 is open: the board does not hold 100 % in play'
chk releases/R0544_Cores_Acceptance/docs/gate0_research.md 'the speedup is measured in board units against the Frozen Reference'
for f in releases/R0542_Denise_Core1_Board/tests/target/sitting_c/c1-k-capricorn.log; do
    chk $f '[CK] 200 P n=108 lines=33696 cyc=2615124439'
done
if [ "$bad" -eq 0 ]; then echo "ALL QUOTATIONS PRESENT ($n checks)"; exit 0; fi
echo "$bad of $n checks FAILED"; exit 1
