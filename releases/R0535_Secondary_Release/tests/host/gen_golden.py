#!/usr/bin/env python3
"""
R0535 (specs/secondary_release.md 5.3) - the goldens of the unit test, written from the SPECIFICATION, not from the C.

  golden_event_order.txt   T1: the full seam-event sequence of a three-core, all-arrive release (spec 5.3 T1):
                           the refusal read, the three canary stores, the three parameter stores (each after its sysreg read),
                           dc cvac + dsb on the parameter line, the one CNTFRQ read, then per core in order 1, 2, 3:
                           civac/dsb/rd of the spin word (the pre-check), the counter (t0), the entry address, the store,
                           dc cvac, dsb, sev, the poll (one fetch of l_state: the fake secondary has arrived at the sev), the
                           counter, the snapshot (the 44 NAMED fields of spec 2.2, in offset order, each civac/dsb/rd), the spin
                           read-back, the canary fetch (classification: stk=ok needs it, spec 2.5).
  golden_fatal.txt         T14: core 0's FATAL line for the test's arguments (spec 2.5, grammar G5).

The fake machine's constants (TTBR0, MAIR, TCR, the entry address) are the test's (test_smp_rpi4.c, "the fake machine"); they are
repeated here because the golden states what the test must observe.  Event spellings are the test's event log's.

Usage: gen_golden.py <output-dir>
"""
import os
import sys

TTBR0, MAIR, TCR, ENTRY = 0x0000000000123000, 0x00000000000004FF, 0x0000000200803519, 0x0000000000111490
CANARY = 0x53544B43414E4152

# spec 2.2: the record's named fields, early area then late area, in offset order (the spares are not named)
EARLY = ["e_step", "e_entry_x0", "e_curel", "e_midr", "e_mpidr", "e_sctlr_el2", "e_hcr_el2", "e_actlr_el2", "e_cpuactlr",
         "e_cpuectlr0", "e_cpuectlr1", "e_cntfrq", "e_daif", "e_cptr_el2", "e_cpacr_el1", "e_cnthctl_el2", "e_mdcr_el2",
         "e_cntkctl_el1", "e_cptr_after", "e_cpacr_after", "e_f_valid", "e_f_vec", "e_f_esr", "e_f_elr", "e_f_far", "e_f_spsr",
         "e_f_curel"]
LATE = ["l_state", "l_arrival", "l_fpcr", "l_fp_ok", "l_sctlr_el1", "l_ttbr0", "l_step", "l_stk_ok", "l_wakes", "l_f_valid",
        "l_f_vec", "l_f_esr", "l_f_elr", "l_f_far", "l_f_spsr", "l_f_curel", "l_sp"]
assert len(EARLY) == 27 and len(LATE) == 17


def fetch(lab):
    return ["CIVAC " + lab, "DSB", "RD " + lab]


def h16(v):
    return "0x%016X" % v


def events():
    ev = ["SYS SCTLR_EL1"]
    ev += ["WR stack%d.canary %s" % (n, h16(CANARY)) for n in (1, 2, 3)]
    ev += ["SYS TTBR0_EL1", "WR param.ttbr0 " + h16(TTBR0), "SYS MAIR_EL1", "WR param.mair " + h16(MAIR),
           "SYS TCR_EL1", "WR param.tcr " + h16(TCR), "CVAC param.ttbr0", "DSB", "FREQ"]
    for n in (1, 2, 3):
        w = "spin%d" % n
        ev += fetch(w) + ["CNT", "ENTRY", "WR %s %s" % (w, h16(ENTRY)), "CVAC " + w, "DSB", "SEV"]
        ev += fetch("rec%d.l_state" % n) + ["CNT"]
        for f in EARLY + LATE:
            ev += fetch("rec%d.%s" % (n, f))
        ev += fetch(w)
        ev += fetch("stack%d.canary" % n)
    return ev


def fatal():
    # smp_core0_fatal(esr=0x96000005, elr=0x111234, far=0x1000000000, spsr=0x3C5, vec=4): EC 0x25 = dabt-same (spec 2.5 table)
    return "\n[SMP] FATAL core 0 el=1 vec=4 esr=0x96000005 elr=0x0000000000111234 far=0x0000001000000000 spsr=0x00000000000003C5 ec=dabt-same halted\n"


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "golden_event_order.txt"), "w") as f:
        f.write("\n".join(events()) + "\n")
    with open(os.path.join(out, "golden_fatal.txt"), "w") as f:
        f.write(fatal())


if __name__ == "__main__":
    main()
