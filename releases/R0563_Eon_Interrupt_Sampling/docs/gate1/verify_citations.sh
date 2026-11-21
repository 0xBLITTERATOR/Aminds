#!/usr/bin/env bash
# verify_citations.sh - R0563 Gate 1: every file:line (or file:from-to) cited in amendments_draft.txt and spec.txt,
# checked by grep for the text the document says is there. A row is: path | from | to | fixed-string that must occur in lines from..to.
# Run from anywhere; the repository root is the worktree this file lives in. Exit status 1 if any row fails.
# Usage: bash verify_citations.sh   (prints PASS/FAIL per row and a total)
set -u
ROOT="$(cd "$(dirname "$0")/../../../.." && pwd)"
cd "$ROOT" || exit 2
PASS=0; FAIL=0
chk() {
    local f="$1" a="$2" b="$3" s="$4"
    if [ ! -f "$f" ]; then echo "FAIL  $f (no such file)"; FAIL=$((FAIL+1)); return; fi
    if sed -n "${a},${b}p" "$f" | LC_ALL=C /bin/grep -aqF -- "$s"; then
        echo "PASS  $f:$a-$b  [$s]"; PASS=$((PASS+1))
    else
        echo "FAIL  $f:$a-$b  [$s]"; FAIL=$((FAIL+1))
    fi
}
ex() { if [ -e "$1" ]; then echo "PASS  exists: $1"; PASS=$((PASS+1)); else echo "FAIL  missing: $1"; FAIL=$((FAIL+1)); fi; }

echo "== registers"
chk CORRECTNESS_CAMPAIGN_STATE.md 350 350 "**H-7**"
chk CORRECTNESS_CAMPAIGN_STATE.md 350 350 "Figure 5-11 does not fix the point"
chk MACHINE_TIMING_MILESTONE_STATE.md 1606 1606 "H-7"
chk MACHINE_TIMING_MILESTONE_STATE.md 1606 1606 "same CCK as the previous boundary"
chk MACHINE_TIMING_MILESTONE_STATE.md 1461 1461 "IPL sample point, Figure 5-11"
chk CUSTOM_CHIPSET_MILESTONE_STATE.md 580 580 "H-7"
chk CUSTOM_CHIPSET_MILESTONE_STATE.md 580 580 "R0408 disposed of it explicitly"
chk HISTORICAL_BOOT_MILESTONE_STATE.md 193 193 "H-7"
chk HISTORICAL_BOOT_MILESTONE_STATE.md 193 193 "R0408 disposed of it explicitly"
chk SIMD_PATHS_MILESTONE_STATE.md 90 90 "R0563"
chk Aminds_Development_Manifest_v2.1.md 1975 1975 "Every interrupt source"

echo "== ADR-0012"
chk docs/adr/0012-autovectored-interrupt-entry.md 437 437 "The instruction-boundary poll"
echo "== ADR-0013"
chk docs/adr/0013-cck-master-clock-and-machine-step.md 219 222 "pending interrupts are"
chk docs/adr/0013-cck-master-clock-and-machine-step.md 219 222 "sampled at the start of a step"
chk docs/adr/0013-cck-master-clock-and-machine-step.md 263 263 "H-7"
chk docs/adr/0013-cck-master-clock-and-machine-step.md 265 276 "Annotation, 2026-09-11"
chk docs/adr/0013-cck-master-clock-and-machine-step.md 274 275 "H-7"
chk docs/adr/0013-cck-master-clock-and-machine-step.md 369 370 "point per H-7"
chk docs/adr/0013-cck-master-clock-and-machine-step.md 377 379 "H-6 and H-7"
echo "== ADR-0015"
chk docs/adr/0015-timed-bus-path.md 256 262 "AMENDED IN PLACE by ADR-0036 Amendment A2"
chk docs/adr/0015-timed-bus-path.md 403 412 "boundary CCK (H-7's convention, unchanged)"
chk docs/adr/0015-timed-bus-path.md 403 403 "10."
chk docs/adr/0015-timed-bus-path.md 501 501 "(H-2, H-3, H-6, H-7)"
chk docs/adr/0015-timed-bus-path.md 502 509 "Annotation, 2026-09-11"
chk docs/adr/0015-timed-bus-path.md 506 506 "H-7 remaining from this list"
echo "== ADR-0023"
chk docs/adr/0023-interrupt-backbone.md 169 177 "stays exactly what its contract says"
chk docs/adr/0023-interrupt-backbone.md 330 335 "H-7, recorded"
chk docs/adr/0023-interrupt-backbone.md 330 335 "Figure 5-11 re-read is deferred"
chk docs/adr/0023-interrupt-backbone.md 414 415 "H-7's re-read lands there"
chk docs/adr/0023-interrupt-backbone.md 422 422 "## Amendment A1 (R0530)"
echo "== ADR-0024"
chk docs/adr/0024-e-synchronized-access.md 207 213 "H-7 disposition"
chk docs/adr/0024-e-synchronized-access.md 207 213 "bus-trace/Visual68000"
chk docs/adr/0024-e-synchronized-access.md 298 298 "## Amendment A1 (R0451"
chk docs/adr/0024-e-synchronized-access.md 334 334 "H-7"
echo "== Reference: am_machine.c"
chk reference/src/machine/am_machine.c 254 258 "H-7's convention"
chk reference/src/machine/am_machine.c 254 258 "legible in the sources on hand"
chk reference/src/machine/am_machine.c 283 283 "am_chipset_ipl(&machine->chipset, &level)"
chk reference/src/machine/am_machine.c 312 312 "machine->bus.external_ipl"
chk reference/src/machine/am_machine.c 335 336 "prev_ipl"
chk reference/src/machine/am_machine.c 384 384 "machine->cpu.stopped"
chk reference/src/machine/am_machine.c 378 378 "am_bus_instruction_boundary"
chk reference/src/machine/am_machine.c 600 600 "am_bus_instruction_boundary"
chk reference/src/machine/am_machine.c 384 406 "return am_bus_elapse(&machine->bus, 1u"
chk reference/src/machine/am_machine.c 219 219 "am_machine_step"
chk reference/src/machine/am_machine.c 144 144 "am_machine_reset"
echo "== Reference: am_bus.c"
chk reference/src/machine/am_bus.c 457 457 "am_bus_reset"
chk reference/src/machine/am_bus.c 481 481 "bus->prev_ipl = 0u"
chk reference/src/machine/am_bus.c 496 496 "bus->external_ipl = 0u"
chk reference/src/machine/am_bus.c 481 496 "bus->external_ipl"
chk reference/src/machine/am_bus.c 500 500 "am_bus_cpu_cycle"
chk reference/src/machine/am_bus.c 536 536 "settle_debt(bus, storage)"
echo "== Reference: am_chipset.c"
chk reference/src/machine/am_chipset.c 174 193 "EAGER, NEVER LAZY"
chk reference/src/machine/am_chipset.c 194 194 "static void derive_ipl"
chk reference/src/machine/am_chipset.c 350 350 "am_chipset_reset"
chk reference/src/machine/am_chipset.c 368 368 "chipset->ipl = 0u"
chk reference/src/machine/am_chipset.c 1033 1033 "am_chipset_ipl"
chk reference/src/machine/am_chipset.c 1397 1397 "am_chipset_custom_write"
chk reference/src/machine/am_chipset.c 1999 2002 "aud_dat_write_event"
chk reference/src/machine/am_chipset.c 2001 2001 "derive_ipl(chipset)"
chk reference/src/machine/am_chipset.c 2486 2490 "AM_CHIPSET_INT_SETCLR"
chk reference/src/machine/am_chipset.c 2587 2591 "AM_CHIPSET_CUSTOM_INTREQ"
chk reference/src/machine/am_chipset.c 2588 2589 "AM_CHIPSET_INT_PORTS"
chk reference/src/machine/am_chipset.c 2591 2591 "derive_ipl(chipset)"
chk reference/src/machine/am_chipset.c 3353 3353 "derive_ipl(chipset)"
chk reference/src/machine/am_chipset.c 3352 3352 "AM_CHIPSET_INT_DSKSYN"
chk reference/src/machine/am_chipset.c 4545 4545 "am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2)"
chk reference/src/machine/am_chipset.c 5426 5426 "aud_dat_write_event"
chk reference/src/machine/am_chipset.c 5426 5435 "aud_ip(chipset, channel)"
chk reference/src/machine/am_chipset.c 5434 5435 "AM_CHIPSET_INT_AUD0"
chk reference/src/machine/am_chipset.c 6066 6066 "AM_CHIPSET_INT_DSKBLK"
chk reference/src/machine/am_chipset.c 6246 6246 "AM_CHIPSET_INT_DSKBLK"
chk reference/src/machine/am_chipset.c 6408 6408 "AM_CHIPSET_INT_TBE"
chk reference/src/machine/am_chipset.c 6522 6522 "AM_CHIPSET_INT_RBF"
chk reference/src/machine/am_chipset.c 7324 7324 "AM_CHIPSET_INT_BLIT"
chk reference/src/machine/am_chipset.c 10267 10267 "am_chipset_tick"
chk reference/src/machine/am_chipset.c 10376 10376 "AM_CHIPSET_INT_VERTB"
chk reference/src/machine/am_chipset.c 10399 10399 "am_chipset_custom_write has no timing"
chk reference/src/machine/am_chipset.c 10650 10650 "AM_CHIPSET_INT_PORTS"
chk reference/src/machine/am_chipset.c 10656 10656 "AM_CHIPSET_INT_EXTER"
chk reference/src/machine/am_chipset.c 10876 10876 "derive_ipl(chipset)"
chk reference/src/machine/am_memory.c 822 822 "am_chipset_custom_write_offset"
echo "== Reference: headers"
chk reference/include/aminds/am_chipset.h 1487 1506 "ipl is DERIVED"
chk reference/include/aminds/am_chipset.h 2954 2955 "am_den_dl_t den_dl;"
chk reference/include/aminds/am_chipset.h 3267 3275 "H-7's convention, unchanged"
chk reference/include/aminds/am_machine.h 260 260 "H-7"
chk reference/include/aminds/am_bus.h 262 262 "H-7"
chk reference/include/aminds/am_bus.h 476 476 "uint8_t prev_ipl"
chk reference/include/aminds/am_bus.h 521 521 "uint8_t external_ipl"
chk reference/README.md 1 400 "The procedure"
chk reference/README.md 1 400 "frozen-reference-r0557"
chk tests/check_reference_frozen.sh 1 20 "check_reference_frozen"
echo "== new machine"
chk src/machine/am_machine.c 431 435 "H-7's convention"
chk src/machine/am_machine.c 431 435 "legible in the sources on hand"
chk src/machine/am_machine.c 460 460 "am_chipset_ipl(&machine->chipset, &level)"
chk src/machine/am_machine.c 489 489 "machine->bus.external_ipl"
chk src/machine/am_machine.c 512 513 "prev_ipl"
chk src/machine/am_machine.c 561 561 "machine->cpu.stopped"
chk src/machine/am_machine.c 555 555 "am_bus_instruction_boundary"
chk src/machine/am_machine.c 778 778 "am_bus_instruction_boundary"
chk src/machine/am_machine.c 561 583 "return am_bus_elapse(&machine->bus, 1u"
chk src/machine/am_machine.c 324 324 "am_machine_step"
chk src/machine/am_machine.c 288 288 "am_machine_reset"
chk src/hal/rpi4/main.c 278 286 "offsetof(am_chipset_t, dsk_pt)"
chk src/machine/am_machine.c 1121 1121 "HASH-EXCLUSIONS (ADR-0069 D2)"
chk src/machine/am_machine.c 1121 1205 "HASH-EXCLUSIONS-END"
chk src/machine/am_machine.c 1176 1176 "am_chipset_t.den_hpos"
chk src/machine/am_machine.c 1205 1205 "HASH-EXCLUSIONS-END"
chk src/machine/am_machine.c 1262 1262 "m->timing.cck"
chk src/machine/am_machine.c 1270 1270 "b->prev_ipl"
chk src/machine/am_machine.c 1280 1280 "cs->ipl"
chk src/machine/am_machine.c 1597 1597 "am_chipset_state_equal"
chk src/machine/am_bus.c 508 508 "am_bus_reset"
chk src/machine/am_bus.c 532 532 "bus->prev_ipl = 0u"
chk src/machine/am_bus.c 547 547 "bus->external_ipl = 0u"
chk src/machine/am_bus.c 532 547 "bus->external_ipl"
chk src/machine/am_bus.c 551 551 "am_bus_cpu_cycle"
chk src/machine/am_bus.c 587 587 "settle_debt(bus, storage)"
chk src/machine/am_chipset.c 222 222 "static void derive_ipl"
chk src/machine/am_chipset.c 372 372 "am_chipset_reset"
chk src/machine/am_chipset.c 390 390 "chipset->ipl = 0u"
chk src/machine/am_chipset.c 996 996 "am_chipset_ipl"
chk src/machine/am_chipset.c 1360 1360 "am_chipset_custom_write"
chk src/machine/am_chipset.c 1953 1956 "aud_dat_write_event"
chk src/machine/am_chipset.c 2440 2444 "AM_CHIPSET_INT_SETCLR"
chk src/machine/am_chipset.c 2549 2553 "AM_CHIPSET_CUSTOM_INTREQ"
chk src/machine/am_chipset.c 2550 2551 "AM_CHIPSET_INT_PORTS"
chk src/machine/am_chipset.c 2553 2553 "derive_ipl(chipset)"
chk src/machine/am_chipset.c 3313 3314 "derive_ipl(chipset)"
chk src/machine/am_chipset.c 4488 4488 "am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2)"
chk src/machine/am_chipset.c 5384 5384 "aud_dat_write_event"
chk src/machine/am_chipset.c 5807 5812 "aud_lazy_debt"
chk src/machine/am_chipset.c 5812 5812 "_Static_assert(offsetof(am_chipset_t, aud_lazy_left)"
chk src/machine/am_chipset.c 7940 7940 "am_chipset_tick"
chk src/machine/am_chipset.c 8420 8420 "derive_ipl(chipset)"
chk src/machine/am_memory.c 843 843 "am_chipset_custom_write_offset"
chk include/aminds/am_chipset.h 2909 2923 "uint32_t aud_lazy_debt;"
chk include/aminds/am_chipset.h 2917 2917 "am_chipset_state_equal"
chk include/aminds/am_chipset.h 3261 3269 "H-7's convention, unchanged"
chk include/aminds/am_machine.h 317 317 "H-7"
chk include/aminds/am_bus.h 265 265 "H-7"
chk include/aminds/am_bus.h 524 524 "uint8_t external_ipl"
echo "== size pins"
chk src/hal/rpi4/main.c 250 250 "sizeof(am_machine_t) == 1486048u"
chk tests/machine/test_disk_drive.c 1416 1416 "sizeof(am_machine_t) == 1486048u"
chk tests/machine/test_disk_drive.c 1434 1434 "sizeof(am_machine_t) == 1486048u"
chk src/hal/rpi4/mmu.h 32 32 "1,485,984"
echo "== tests"
chk tests/machine/test_machine_boundary_poll.c 33 33 "H-7"
chk tests/machine/test_machine_boundary_poll.c 1208 1208 "H-7"
chk tests/machine/test_machine_interrupts.c 635 635 "THE WHOLE CHAIN, in one step"
chk tests/machine/test_machine_interrupts.c 927 927 "two further steps execute the handler's own NOPs"
chk tests/machine/test_copper.c 1571 1571 "THE WHOLE DOCUMENTED CHAIN"
chk tests/machine/test_agnus_skeleton.c 910 910 "THE WHOLE CHAIN, in one step"
chk CMakeLists.txt 2485 2498 "R0530_TESTS"
chk CMakeLists.txt 2490 2490 "R0530_TESTS"
chk releases/R0530_Workbench_Hang/tests/host/r0530_common.h 1 30 "built TWICE"
echo "== existence"
for f in tests/check_hash_coverage.sh tests/check_bus_discipline.sh tests/check_audio_lazy_structure.sh tests/check_reference_frozen.sh \
  releases/R0559_Lazy_Audio/tests/host/oracle_r0559.sh releases/R0559_Lazy_Audio/tests/host/r0559_copper_barriers.golden \
  releases/R0530_Workbench_Hang/tests/host/mutate_irq_level.sh releases/R0530_Workbench_Hang/tests/host/check_level_latch_text.sh \
  releases/R0462_Drive_And_Medium/tests/host/drive_host_harness.h releases/R0522_Board_Hash tools/board_compare.sh tests/check_board_hash.sh \
  reference/corrections/R0557_sprite_control_line.patch golden/workbench_13/manifest.txt golden/capricorn_one/manifest.txt golden/state_of_the_art/manifest.txt \
  releases/R0563_Eon_Interrupt_Sampling/R0563_Eon_Interrupt_Sampling.md releases/R0563_Eon_Interrupt_Sampling/docs/gate0_research.md \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate0/t1_primary_sources.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate0/t2_golden_differences.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate0/t3_t4_t5_rule_amendments_question.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate0/tools/run3.sh \
  releases/R0556_Spooky_Missing_Pictures/docs/adr_0037_a2_0026_a2.md releases/R0557_Spooky_Artefacts/docs/adr_0028_a1.md \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_reference.diff.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_goldens_run.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_changed_f_lines.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_end_totals.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_counters.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_machine_tests.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_eon_script_timeline_designed.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_eon_script_timeline_base.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/scenario_cpu_level_output.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/scenario_chipset_level_output.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/scenario_t11_t12_output.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/prototype_sizes.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/eon_late_wrapper.sh.txt; do ex "$f"; done

echo "== two-tree identity of the derive body (the amendments and spec say 'identical in both trees')"
A=$(sed -n '/^static void derive_ipl/,/^}/p' reference/src/machine/am_chipset.c | md5sum | cut -d' ' -f1)
B=$(sed -n '/^static void derive_ipl/,/^}/p' src/machine/am_chipset.c | md5sum | cut -d' ' -f1)
if [ "$A" = "$B" ]; then echo "PASS  derive_ipl body identical in reference/ and src/ ($A)"; PASS=$((PASS+1)); else echo "FAIL  derive_ipl bodies differ"; FAIL=$((FAIL+1)); fi
echo "== single caller of am_chipset_ipl in each tree (the amendments say one)"
for t in reference/src/machine src/machine; do
  n=$(LC_ALL=C /bin/grep -rn "am_chipset_ipl(" $t --include=*.c | LC_ALL=C /bin/grep -v "^\S*:[0-9]*: *\*\|^[^:]*:[0-9]*:\s*/\?\*" | LC_ALL=C /bin/grep -vc "^$t/am_chipset.c")
  if [ "$n" = "1" ]; then echo "PASS  $t: one non-comment caller of am_chipset_ipl outside am_chipset.c"; PASS=$((PASS+1)); else echo "FAIL  $t: $n callers"; FAIL=$((FAIL+1)); fi
done
echo "== no ipl reader in am_cores.c / am_denise.c / am_paula.c"
n=$(LC_ALL=C /bin/grep -c "am_chipset_ipl\|chipset->ipl\|cs->ipl" src/machine/am_cores.c src/machine/am_denise.c src/machine/am_paula.c | awk -F: '{s+=$2} END{print s}')
if [ "$n" = "0" ]; then echo "PASS  no IPL reader in the line-granular and core files"; PASS=$((PASS+1)); else echo "FAIL  $n hits"; FAIL=$((FAIL+1)); fi
echo "== CC-41 is free; amendment letters"
n=$(LC_ALL=C /bin/grep -rhoE "\bCC-41\b" docs/adr src reference include *.md 2>/dev/null | LC_ALL=C /bin/grep -c .)
if [ "$n" = "0" ]; then echo "PASS  CC-41 unused outside this release's drafts"; PASS=$((PASS+1)); else echo "FAIL  CC-41 appears $n times"; FAIL=$((FAIL+1)); fi
n=$(LC_ALL=C /bin/grep -c "^## Amendment A[0-9]" docs/adr/0023-interrupt-backbone.md)
if [ "$n" = "1" ]; then echo "PASS  ADR-0023 has exactly one numbered amendment (A1)"; PASS=$((PASS+1)); else echo "FAIL  ADR-0023 amendments: $n"; FAIL=$((FAIL+1)); fi
n=$(LC_ALL=C /bin/grep -c "^## Amendment A[0-9]" docs/adr/0013-cck-master-clock-and-machine-step.md docs/adr/0015-timed-bus-path.md | awk -F: '{s+=$2} END{print s}')
if [ "$n" = "0" ]; then echo "PASS  ADR-0013 and ADR-0015 have no numbered amendment"; PASS=$((PASS+1)); else echo "FAIL  $n"; FAIL=$((FAIL+1)); fi

echo "== revision 2 additions (G2 C-1..C-12, N-1..N-8)"
chk Aminds_Development_Manifest_v2.2.md 1980 1980 "Every interrupt source"
chk releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md 641 641 "Figure 5-11 shows IPL2"
chk CORRECTNESS_CAMPAIGN_STATE.md 347 347 "**H-2**"
chk CORRECTNESS_CAMPAIGN_STATE.md 347 347 "charged at instruction end"
chk reference/src/machine/am_chipset.c 5266 5269 "aud_ir"
chk src/machine/am_chipset.c 5209 5212 "aud_ir"
chk src/machine/am_chipset.c 3313 3313 "AM_CHIPSET_INT_DSKSYN"
chk src/machine/am_chipset.c 6177 6177 "AM_CHIPSET_INT_DSKBLK"
chk src/machine/am_chipset.c 6357 6357 "AM_CHIPSET_INT_DSKBLK"
chk src/machine/am_chipset.c 6519 6519 "AM_CHIPSET_INT_TBE"
chk src/machine/am_chipset.c 6633 6633 "AM_CHIPSET_INT_RBF"
chk src/machine/am_chipset.c 7435 7435 "AM_CHIPSET_INT_BLIT"
chk src/machine/am_chipset.c 8054 8054 "AM_CHIPSET_INT_VERTB"
chk src/machine/am_chipset.c 8328 8328 "AM_CHIPSET_INT_PORTS"
chk src/machine/am_chipset.c 8334 8334 "AM_CHIPSET_INT_EXTER"
chk src/machine/am_chipset.c 2550 2551 "AM_CHIPSET_INT_PORTS"
chk src/machine/am_chipset.c 4676 4684 "AM_CHIPSET_COP_FETCH2"
chk src/machine/am_chipset.c 4476 4488 "cop_execute"
chk src/machine/am_bus.c 118 130 "am_chipset_tick(bus->chipset, bus->timing, storage)"
chk src/machine/am_bus.c 96 96 "enter_one_cck"
chk reference/src/machine/am_bus.c 79 79 "enter_one_cck"
chk include/aminds/am_chipset.h 2904 2904 "clx_merged"
chk src/hal/rpi4/main.c 247 247 "5060736u"
chk src/hal/rpi4/main.c 3559 3559 "am_bus_elapse"
chk src/hal/rpi4/main.c 3749 3749 "am_bus_elapse"
chk tests/machine/test_disk_drive.c 1411 1411 "5060736u"
chk tests/machine/test_disk_drive.c 1431 1431 "5060736u"
chk tests/check_cores_default.sh 346 346 "5060736u"
chk tests/check_cores_default.sh 348 349 "1486048"
chk releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh 190 195 "CD4"
chk tools/check_rpi4_boot_image.sh 191 191 "1486048"
chk src/hal/rpi4/mmu.h 22 28 "5,060,736"
chk tests/machine/test_timing_master_clock.c 229 236 "external_ipl"
chk releases/R0530_Workbench_Hang/tests/host/r0530_common.h 136 152 "external_ipl"
chk CMakeLists.txt 4059 4059 "r0559_copper_barriers.golden"
chk CMakeLists.txt 4079 4079 "r0562_barrier_chain.golden"
chk CMakeLists.txt 1917 1917 "aminds_reference"
chk CMakeLists.txt 4053 4053 "aminds_reference"
chk golden/workbench_13/manifest.txt 3 3 "machine be2fe931"
chk src/machine/am_machine.c 1176 1176 "den_hpos"
chk src/machine/am_machine.c 1262 1262 "m->timing.cck"
chk src/machine/am_chipset.c 5812 5812 "aud_lazy_left"
chk docs/adr/0023-interrupt-backbone.md 330 335 "H-7, recorded"
for f in releases/R0562_Core0_HAL/tests/host/r0562_barrier_chain.golden releases/R0563_Eon_Interrupt_Sampling/docs/gate2_blind_review_1.md \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/amendments_draft.md releases/R0563_Eon_Interrupt_Sampling/docs/gate1/spec.md \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/amendments_draft_rev2.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/spec_rev2.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_prototype_reference.diff.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_goldens_run.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_end_totals.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_eon_script_timeline.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_counters.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_machine_tests.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_scenario_output.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_sizes.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_scenario_scratch2.c.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_scenario_scratch5.c.txt \
  releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_scenario_scratch6.c.txt releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_scenario_scratch7.c.txt; do ex "$f"; done
echo "== rev2: the revision 2 prototype diff is clean (no counters) and carries the C-1 names"
n=$(LC_ALL=C /bin/grep -c "R0563CNT\|g_n_" releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_prototype_reference.diff.txt)
if [ "$n" = "0" ]; then echo "PASS  rev2 prototype diff has no counters"; PASS=$((PASS+1)); else echo "FAIL  counters in the diff"; FAIL=$((FAIL+1)); fi
for w in am_chipset_ipl_polled ipl_poll_cck cpu_req_end; do
  if LC_ALL=C /bin/grep -q "$w" releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_prototype_reference.diff.txt; then echo "PASS  rev2 diff names $w"; PASS=$((PASS+1)); else echo "FAIL  rev2 diff lacks $w"; FAIL=$((FAIL+1)); fi
done
n=$(LC_ALL=C /bin/grep -c "cpu_req_valid" releases/R0563_Eon_Interrupt_Sampling/docs/gate1/evidence/rev2_prototype_reference.diff.txt)
if [ "$n" = "0" ]; then echo "PASS  rev2 diff has no cpu_req_valid"; PASS=$((PASS+1)); else echo "FAIL  cpu_req_valid in the rev2 diff"; FAIL=$((FAIL+1)); fi
echo "== rev2: the INTREQ-setting sites the amendment enumerates are all of them (G2 C-6, N-5): every store to chipset->intreq with an OR is accounted for"
for t in reference/src/machine src/machine; do
  n=$(LC_ALL=C /bin/grep -c "chipset->intreq = (uint16_t)(chipset->intreq$\|chipset->intreq = (uint16_t)(chipset->intreq |" $t/am_chipset.c)
  echo "INFO  $t: $n OR-stores of chipset->intreq (amendment A2.3 lists: PORTS/EXTER re-assert x2, DSKSYNC, aud_dat_write_event, DSKBLK x2, TBE, RBF, BLIT, VERTB, PORTS, EXTER; aud_ir has its own form)"
done

echo
echo "TOTAL: $PASS PASS, $FAIL FAIL"
[ "$FAIL" -eq 0 ]
