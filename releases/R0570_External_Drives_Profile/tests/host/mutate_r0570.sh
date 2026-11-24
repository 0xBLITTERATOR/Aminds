#!/usr/bin/env bash
#
# mutate_r0570.sh - R0570's mutants (specs/external_drives_machine.txt 12.6 and the D4.6/D5/D7 facts of 12.5, 8.4; ADR-0091 acceptance
# obligation 3). Each mutant is ONE textual change of the XD code in a scratch copy (outside the repository); the machine is rebuilt from
# the copy with AM_EXT_DRIVES and test_xd_units relinked; the mutant is KILLED when test_xd_units exits non-zero. M1-M3 are the three the
# specification names (the recompute dropped after a pins event, after an insert, after DRESB); the others pin the remaining decisions.
# S1-S4 plant a defect in the TREE's text for the amended structure checks, each of which must then FAIL.
# The unmutated copy is built and run first and must PASS (a runner that cannot pass the base proves nothing).
# Usage: bash mutate_r0570.sh [repo-root]        exit 0 iff the base passes and every mutant is killed
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
W="${TMPDIR:-/tmp}/r0570_mutate"
J="${R0570_J:-3}"
CF="-std=c17 -O2 -Wall -Wextra -Werror -DAM_EXT_DRIVES"
rc=0
echo "=== R0570 mutate_r0570.sh (${ROOT}; scratch ${W}) ==="
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree"; exit 2; }; d="$(dirname "${d}")"; done
[ -e "${W}" ] && rm -r "${W}"
mkdir -p "${W}/t" "${W}/obj"
( cd "${ROOT}" && tar -c src/machine include tools/refexport tests releases/R0462_Drive_And_Medium releases/R0570_External_Drives_Profile/tests ) | tar -x -C "${W}/t"
SRCS="am_cpu am_memory am_timing am_chipset am_denise am_paula am_cia am_kbd_model am_pointing_model am_drive am_bus am_machine"
build_obj() {   # build_obj <tree> <unit> <out.o>
    nice -n 19 cc ${CF} -I"$1/include" -c "$1/src/machine/$2.c" -o "$3"
}
for u in ${SRCS}; do ( build_obj "${W}/t" "$u" "${W}/obj/$u.o" ) & done; wait
for u in ${SRCS}; do [ -f "${W}/obj/$u.o" ] || { echo "  [FAIL] the base unit $u does not compile"; exit 2; }; done
link_run() {   # link_run <tree-of-test> <objdir-with-overrides> -> exit status of test_xd_units
    local t="$1" o="$2" objs="" u
    for u in ${SRCS}; do if [ -f "$o/$u.o" ]; then objs="$objs $o/$u.o"; else objs="$objs ${W}/obj/$u.o"; fi; done
    nice -n 19 cc ${CF} -I"$t/include" -I"$t/releases/R0462_Drive_And_Medium/docs/analysis" "$t/releases/R0570_External_Drives_Profile/tests/host/test_xd_units.c" $objs -o "$o/test_xd_units" -lm -lpthread \
        || return 99
    timeout 900 nice -n 19 "$o/test_xd_units" > "$o/run.log" 2>&1
}
mkdir -p "${W}/base"
if link_run "${W}/t" "${W}/base"; then echo "  [PASS] the unmutated copy: test_xd_units PASSES ($(tail -1 "${W}/base/run.log"))"
else echo "  [FAIL] the unmutated copy does not pass test_xd_units - the runner proves nothing"; exit 1; fi

# mutant <name> <unit> <python: function-scoped old> <new> <why> [equiv]
# An `equiv` mutant is one the reasoning in its <why> shows EQUIVALENT; it is run, and its survival is reported as INFO, not counted.
mutant() {
    local n="$1" u="$2" old="$3" new="$4" why="$5" eq="${6:-}" m="${W}/m_$1" st
    rm -rf "$m"; mkdir -p "$m/src/machine"
    cp "${W}/t/src/machine/$u.c" "$m/src/machine/$u.c"
    if ! python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert t.count(o)==1, ("anchor", t.count(o)); open(p,"w").write(t.replace(o,n,1))' "$m/src/machine/$u.c" "$old" "$new" 2> "$m/anchor.err"; then
        echo "  [FAIL] $n: the anchor is not found exactly once in $u.c ($(tail -1 "$m/anchor.err"))"; rc=1; return
    fi
    mkdir -p "$m/obj"
    if ! nice -n 19 cc ${CF} -I"${W}/t/include" -c "$m/src/machine/$u.c" -o "$m/obj/$u.o" 2> "$m/cc.err"; then
        echo "  [FAIL] $n: the mutant does not compile ($(head -1 "$m/cc.err"))"; rc=1; return
    fi
    link_run "${W}/t" "$m/obj"; st=$?
    if [ -n "$eq" ]; then
        if [ "$st" -eq 0 ]; then echo "  [INFO] $n survives as expected - EQUIVALENT ($why)"
        else echo "  [INFO] $n was declared equivalent but is killed: exit $st ($why) - the declaration is wrong; recorded"; fi
        return
    fi
    if [ "$st" -ne 0 ] && [ "$st" -ne 99 ]; then
        echo "  [PASS] $n KILLED ($why): exit $st, $(grep -c '\[FAIL\]' "$m/obj/run.log") failing check(s), first: $(grep -m1 '\[FAIL\]' "$m/obj/run.log" | cut -c1-140)"
    else
        echo "  [FAIL] $n SURVIVED ($why): test_xd_units exit $st"; rc=1
    fi
}

mutant M1 am_bus "    status = bus_drv_recompute(bus);
    if (status != AM_OK) {
        bus->drv_next = bus->timing->cck + 1u;" "    status = AM_OK;
    if (status != AM_OK) {
        bus->drv_next = bus->timing->cck + 1u;" "spec 12.6: the recompute dropped after a pins event"
mutant M2 am_machine "    status = am_drive_insert(d, medium);
    if (status != AM_OK) {
        return status;
    }
    return am_bus_drive_recompute(&machine->bus);" "    status = am_drive_insert(d, medium);
    if (status != AM_OK) {
        return status;
    }
    return AM_OK;" "spec 12.6: the recompute dropped after an insert"
mutant M3 am_bus "        status = am_drive_dresb(d, now);
        if (status != AM_OK) {
            return status;
        }
    }
    return bus_drv_recompute(bus);" "        status = am_drive_dresb(d, now);
        if (status != AM_OK) {
            return status;
        }
    }
    return AM_OK;" "spec 12.6: the recompute dropped after DRESB"
mutant M4 am_machine "    status = am_drive_eject(d);
    if (status != AM_OK) {
        return status;
    }
    return am_bus_drive_recompute(&machine->bus);" "    status = am_drive_eject(d);
    if (status != AM_OK) {
        return status;
    }
    return AM_OK;" "the recompute dropped after an eject"
mutant M5 am_bus "        status = am_drive_reset(d);
        if (status != AM_OK) {
            return status;
        }
    }
    return bus_drv_recompute(bus);" "        status = am_drive_reset(d);
        if (status != AM_OK) {
            return status;
        }
    }
    return AM_OK;" "the recompute dropped after the units' reset"
mutant M6 am_bus "        bus->drv_next = bus->timing->cck + 1u;   /* site A's loud path" "        (void)0;   /* site A's loud path" "B2-1: site A's loud path removed"
mutant M7 am_bus "            if (am_drive_next_boundary_cck(d) < now) {
                return AM_ERROR_NOT_INITIALIZED;
            }
            if (am_drive_next_boundary_cck(d) == now) {" "            if (am_drive_next_boundary_cck(d) == now) {" "D4.7: the match's own refusal removed - EQUIVALENT: a drive below the clock at a match is also below it at the recompute that ends the match, which refuses with the same status out of enter_one_cck" equiv
mutant M8 am_bus "                int deliver = !lower_serving;" "                int deliver = 1 | (lower_serving & 0);" "D5: every serving drive delivers (M4 b, rejected)"
mutant M9 am_bus "                    bus->twosel++;" "                    (void)0;" "D5.3: twosel not counted"
mutant M10 am_bus "                    live = ((am_chipset_disk_drive_pins(bus->chipset) & am_drive_select_bit(d)) == 0u) ? 1 : 0;" "                    live = -1;" "D4.6: DF3's live SEL3* not read"
mutant M11 am_drive "    if (live_sel == 0) {
        end_run(drive);
    }" "    if (live_sel == 0) {
    }" "D4.6 / B2-2: no run end at a DF3 boundary with SEL3* high"
mutant M12 am_drive "    if (drive->external != 0u && drive->motor == 0u) {" "    if (0) {" "D4.3: the external identification not answered"
mutant M13 am_bus "        if ((pins & am_drive_select_bit(d)) == 0u) {
            value = (uint8_t)(value & am_drive_sense_bits(d));" "        if (1) {
            value = (uint8_t)(value & am_drive_sense_bits(d));" "D4.4: the sense lines ANDed without the selects"
mutant M14 am_bus "    if (bus == NULL || !bus->initialized || bus->ext[2] == NULL) {
        return;
    }
    if (bus->pbon_sel3 < UINT32_MAX) {" "    if (bus == NULL || !bus->initialized) {
        return;
    }
    if (bus->pbon_sel3 < UINT32_MAX) {" "5.5b.3: pbon_sel3 counted without DF3"
mutant M15 am_drive "    sel0_now = ((pins & drive->sel_pin) == 0u);   /* R0570 (ADR-0091 D4.2): the drive's OWN select */" "    sel0_now = ((pins & AM_DRIVE_PIN_SEL0) == 0u);" "D4.2: every drive latched on SEL0*"
mutant M16 am_bus "        status = am_drive_pins_event(d, bus->chipset, bus->timing->cck);
        if (status != AM_OK && first == AM_OK) {" "        status = (u == 0u) ? am_drive_pins_event(d, bus->chipset, bus->timing->cck) : AM_OK;
        if (status != AM_OK && first == AM_OK) {" "D4.5: the pins event told to DF0 only"
mutant M17 am_machine "    if (unit != 0u) {
        uint8_t u8 = (uint8_t)unit;
        line->trk_stream" "    if (0) {
        uint8_t u8 = (uint8_t)unit;
        line->trk_stream" "D6.3: the unit not folded into the track-write stream"
mutant M18 am_machine "    if (m->profile->ext_drives != 0u) {" "    if (0) {" "D7.2: the attached units not hashed"
mutant M19 am_machine "            LH(e->sel_pin); LH(e->external); LH(e->unit);" "            LH(e->sel_pin); LH(e->external);" "D7.2 / C2-8: a unit's unit number not hashed"
mutant M20 am_drive "    if (!deliver) {
        return AM_OK;   /* R0570 (ADR-0091 D5.2): nor its index pulse" "    if (0) {
        return AM_OK;   /* R0570 (ADR-0091 D5.2): nor its index pulse" "D5.2: the index pulse delivered with deliver 0"
mutant M21 am_machine "    if (profile->ext_drives > 3u) {" "    if (profile->ext_drives > 4u) {" "spec 2.3: ext_drives 4 admitted"

# S1-S4: the amended structure checks, each on a planted defect in a copy of the tree's text
plant() {   # plant <name> <check> <file> <old> <new> <why>
    local n="$1" c="$2" f="$3" old="$4" new="$5" why="$6" s="${W}/s_$1"
    rm -rf "$s"; mkdir -p "$s"
    ( cd "${ROOT}" && tar -c src include tools tests CMakeLists.txt ) | tar -x -C "$s"
    if ! python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert t.count(o)==1, ("anchor", t.count(o)); open(p,"w").write(t.replace(o,n,1))' "$s/$f" "$old" "$new" 2> "$s/anchor.err"; then
        echo "  [FAIL] $n: the anchor is not found exactly once in $f"; rc=1; return
    fi
    if ( cd "$s" && bash "$c" > "$s/out.log" 2>&1 ); then echo "  [FAIL] $n: $c PASSES on the planted defect ($why)"; rc=1
    else echo "  [PASS] $n: $c FAILS on the planted defect ($why): $(grep -m1 '\[FAIL\]' "$s/out.log" | sed 's/^ *//' | cut -c1-140)"; fi
}
plant S1 tests/check_drive_event_closure.sh src/machine/am_machine.c "    status = am_bus_drive_units_reset(&machine->bus);" "    status = am_bus_drive_units_reset(&machine->bus); am_bus_drive_cra_pbon(&machine->bus);" "a second caller of the PBON counter"
plant S2 tests/check_hash_coverage.sh src/machine/am_machine.c "            LH(e->sel_pin); LH(e->external); LH(e->unit);" "            LH(e->sel_pin); LH(e->external);" "am_drive_t.unit neither hashed nor excluded"
plant S3 tests/check_disk_sense_structure.sh src/machine/am_chipset.c "    value = sense_bits;
#else" "    value = (uint8_t)(sense_bits | 0x04u);
#else" "the XD value not the bus's composition"
plant S4 tests/check_component_observation.sh tools/refexport/refexport.c "if (r == 0) s->xinserted[x] = xspare;" "s->xinserted[x] = xspare;" "the unit's xinserted set before the insert's success"
plant S5 tests/check_bus_discipline.sh src/machine/am_bus.c "                status = am_drive_word_boundary_ex(d, bus->chipset, now, deliver, live);" "                status = AM_OK;" "the XD boundary call removed from enter_one_cck"
plant S6 tests/check_drive_event_closure.sh src/machine/am_bus.c "                    live = ((am_chipset_disk_drive_pins(bus->chipset) & am_drive_select_bit(d)) == 0u) ? 1 : 0;" "                    live = 1;" "DF3's live read removed"
[ "$rc" -eq 0 ] && echo "R0570 MUTANTS: PASS (the base passes, every mutant killed, every planted defect caught)" || echo "R0570 MUTANTS: FAIL"
exit "$rc"
