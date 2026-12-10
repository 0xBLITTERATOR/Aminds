#!/usr/bin/env bash
# R0565 (spec J item 7): THE TWIN TEXTS. The seven rules A-G are the same text in both trees - the new machine (src/, include/)
# and the corrected Frozen Reference (reference/src, reference/include) - statement for statement. This extracts each rule's code
# from both trees and requires the two extracts equal (R0563's check_ipl_text.sh shape):
#   A  the DSKLEN starting write's clear (the start branch's `dsk_active = 1u;` and the line after it);
#   B  the CIA output block: am_cia.c and am_cia.h, which are identical files in both trees (whole-file) but for R0561's one declared A1
#      block in each new-machine file (below, B_DECL; R0561's rebase, 2026-12-07);
#   C  the window table's CHIP row and resolve_cycle (the offset mask);
#   D  bpl_ddf_window, the whole function, with ONE declared substitution (ADR-0026 A3 addendum D-A3.1 (A3.2), below);
#   E  ae_consumed_bytes, the whole function, and am_cpu.c/am_cpu.h whole-file (identical files in both trees);
#   F  the machine step's clause (1b) and am_cpu_take_trace (inside am_cpu.c, checked whole-file under E);
#   G  am_timing.c and am_timing.h whole-file (identical), and the BEAM_WRITE route in am_memory.c and am_bus_field_flop_write.
# Each rule also has its signature line asserted present (a rule both trees lack would otherwise compare equal).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
cd "$ROOT" || exit 2
python3 -I - <<'PY'
import re, sys
fail = 0
def rd(p): return open(p, encoding="utf-8").read()
def ok(m): print("  [PASS] " + m)
def bad(m):
    global fail
    print("  [FAIL] " + m); fail = 1
def func(src, name):
    m = re.search(r"^[a-z][^\n;]*\b" + re.escape(name) + r"\([^;{]*\)\s*\{", src, re.M)
    if not m: return None
    i = m.start(); depth = 0; j = src.index("{", m.start())
    while j < len(src):
        c = src[j]
        if c == "{": depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0: return src[i:j + 1]
        j += 1
    return None
def block(src, start, end):
    a = src.find(start)
    if a < 0: return None
    b = src.find(end, a)
    return None if b < 0 else src[a:b + len(end)]
N, R = "", "reference/"
def both(label, getter, sig):
    a = getter(N); b = getter(R)
    if a is None or b is None:
        bad(f"{label}: not found in {'the new machine' if a is None else 'the Reference'}"); return
    if sig not in a:
        bad(f"{label}: the signature {sig!r} is missing"); return
    if a == b: ok(f"{label}: equal in both trees ({len(a.splitlines())} lines), signature present")
    else: bad(f"{label}: the two trees DIFFER")
both("A the DSKLEN starting write", lambda t: block(rd(t + "src/machine/am_chipset.c"), "chipset->dsk_active = 1u;\n                chipset->dsk_synced", "WORDSYNC gate */\n"),
     "chipset->dsk_synced = 0u;")
# B: ONE DECLARED, EXACT REMOVAL PER FILE (R0561's rebase onto main, 2026-12-07; ADR-0022 Amendment A1 D3, RATIFIED by Francesco 2026-11-15,
# "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"; releases/R0561_Lazy_CIA/docs/rebase_record.txt). A1 adds to the NEW MACHINE's am_cia.c and
# am_cia.h one block each - am_cia_advance and am_cia_horizon, the two pure helpers of the chipset's deferred E ticks, with their comments -
# and to nothing else in either file; the Frozen Reference has no deferred state and keeps its files. So rule B's whole-file comparison is
# made with that one block removed from the new machine's file: it must start with B_START and end with B_END, occur EXACTLY ONCE, and with
# it removed the new machine's file must equal the Reference's character for character, so nothing else in either file can drift (rule D's
# shape). [Was: both("whole file src/machine/am_cia.c" / "include/aminds/am_cia.h", ...) with the two files equal.]
# [2026-12-08: CONFIRMED by Francesco, header "Controllo", as received: "a: confermo (Recommended)" (releases/R0561_Lazy_CIA/docs/risposta_rebase.md):
# rule B admits one declared A1 block per CIA file; spec J item 7's text is unchanged.]
B_DECL = {
    "src/machine/am_cia.c": ("/*\n * R0561 (ADR-0022 Amendment A1 D3, RATIFIED 2026-11-15) - n E TICKS AT ONCE.\n", "    return best;\n}\n\n"),
    "include/aminds/am_cia.h": ("/*\n * R0561 (ADR-0022 Amendment A1 D3, RATIFIED 2026-11-15: \"R0561: ratifico;\n", "uint32_t am_cia_horizon(const am_cia_t *cia);\n\n"),
}
def b_declared(f, sig):
    a = rd(N + f); b = rd(R + f); st, en = B_DECL[f]
    if sig not in a:
        bad(f"B whole file {f}: the signature {sig!r} is missing"); return
    i = a.find(st); j = a.find(en, i) if i >= 0 else -1
    if a.count(st) != 1 or j < 0 or b.count(st) != 0:
        bad(f"B whole file {f}: the declared A1 block does not occur exactly once in the new machine (start {a.count(st)}, end {'found' if j >= 0 else 'missing'}) or occurs in the Reference ({b.count(st)})"); return
    if a[:i] + a[j + len(en):] == b:
        ok(f"B whole file {f}: equal in both trees but for the one declared A1 block ({len(a[i:j + len(en)].splitlines())} lines; {len(b.splitlines())} lines otherwise), signature present")
    else:
        bad(f"B whole file {f}: the two trees DIFFER beyond the declared A1 block")
for f, sig in (("src/machine/am_cia.c", "cia->sdr_out_left = AM_CIA_SDR_OUT_UNDERFLOWS;"), ("include/aminds/am_cia.h", "#define AM_CIA_SDR_OUT_UNDERFLOWS 16u")):
    b_declared(f, sig)
for f, sig in (("src/machine/am_cpu.c", "static uint32_t ae_consumed_bytes(uint16_t op, uint8_t is_write)"), ("include/aminds/am_cpu.h", "uint8_t trace_pending;"),
               ("src/machine/am_timing.c", "if (timing->vpos >= frame_line_count(timing)) {"), ("include/aminds/am_timing.h", "am_timing_set_field_long")):
    both(f"whole file {f}", lambda t, f=f: rd(t + f), sig)
both("C the CHIP row", lambda t: block(rd(t + "src/machine/am_memory.c"), "{ 0x000000u, 0x1FFFFFu,", "\n"), "AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED")
both("C resolve_table (the offset mask)", lambda t: func(rd(t + "src/machine/am_memory.c"), "resolve_table"), "r->offset &= (AM_MEMORY_CHIP_SIZE - 1u);")   # R0584 (ADR-0016 A2): the table loop moved unchanged out of resolve_cycle into resolve_table (its out pointer is r); was resolve_cycle and "r.offset &= (AM_MEMORY_CHIP_SIZE - 1u);"
# D: ONE DECLARED, EXACT SUBSTITUTION (ADR-0026 A3, addendum D-A3.1 (A3.2), RATIFIED by Francesco 2026-11-22, "a: ratifico (Recommended)"):
# the new machine writes D's clause in an equivalent form (held over every input by check_d_addendum_equiv.sh) with its reason comment
# above it; the Frozen Reference keeps the spec's text. D_OLD must occur EXACTLY ONCE in the Reference's bpl_ddf_window and D_NEW EXACTLY
# ONCE in the new machine's; with D_OLD replaced by D_NEW the Reference's function must equal the new machine's character for character, so
# nothing else in the function can drift. [R0565 Gate 4, 2026-11-22. Was: both("D bpl_ddf_window", ...) with the two texts equal.]
D_OLD = "    if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {\n"
D_NEW = (
    '    /* ADR-0026 A3, addendum D-A3.1 (A3.2) (R0565 Gate 4; RATIFIED by\n'
    '     * Francesco 2026-11-22, "a: ratifico (Recommended)"): THE NEW MACHINE\n'
    "     * WRITES D's CLAUSE IN AN EQUIVALENT FORM, ON PURPOSE. The spec's\n"
    '     * "stop + unit <= $D8 || clamped_stop == $D8" is written here as\n'
    '     * "stop + unit <= $D8 + unit * (clamped_stop == $D8)". The two are the\n'
    '     * same function: stop is at most $D8 at this point, so with a clamped\n'
    '     * stop of $D8 both are true, and otherwise both read stop + unit <= $D8.\n'
    '     * Checked exhaustively: every DDFSTRT and DDFSTOP from 0 to 1023, in both\n'
    '     * modes, gives the same window (R0565 tests/host/check_d_addendum_equiv.sh,\n'
    "     * 0 of 2,097,152 differ). The reason is not behaviour. With the spec's\n"
    '     * text the board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined\n'
    '     * per-colour-clock function (enter_one_cck.part.0) differently, the audio\n'
    '     * arcs placed behind cop_tick and spr_tick, and on Spooky Town rule L\n'
    "     * failed at t = 10 (-9,905 us, boot 1 of R0565's sitting); this text gives\n"
    "     * back R0563's sat layout there. That the layout costs the time is\n"
    '     * INFERRED, not established (R0565 docs/gate4/t10_investigation.md). The\n'
    "     * Frozen Reference keeps the spec's text; check_r0565_twins.sh declares\n"
    '     * this one substitution. */\n'
    '    if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {\n'
)
def d_declared():
    a = func(rd(N + "src/machine/am_chipset.c"), "bpl_ddf_window"); b = func(rd(R + "src/machine/am_chipset.c"), "bpl_ddf_window")
    if a is None or b is None:
        bad(f"D bpl_ddf_window: not found in {'the new machine' if a is None else 'the Reference'}"); return
    if "clamped_stop == AM_CHIPSET_DDF_MAX" not in a:
        bad("D bpl_ddf_window: the signature 'clamped_stop == AM_CHIPSET_DDF_MAX' is missing"); return
    if b.count(D_OLD) != 1 or a.count(D_NEW) != 1:
        bad(f"D bpl_ddf_window: the declared substitution does not apply exactly once (the spec's clause {b.count(D_OLD)} time(s) in the Reference, the addendum's text {a.count(D_NEW)} time(s) in the new machine)"); return
    if b.replace(D_OLD, D_NEW) == a:
        ok(f"D bpl_ddf_window: equal in both trees but for the one declared substitution of D-A3.1 (A3.2) ({len(a.splitlines())} / {len(b.splitlines())} lines), signature present")
    else:
        bad("D bpl_ddf_window: the two trees DIFFER beyond the declared substitution")
d_declared()
both("E ae_consumed_bytes", lambda t: func(rd(t + "src/machine/am_cpu.c"), "ae_consumed_bytes"), "ea_extension_bytes")
both("F am_cpu_take_trace", lambda t: func(rd(t + "src/machine/am_cpu.c"), "am_cpu_take_trace"), "am_cpu_raise_exception(cpu, memory, 9u)")
both("F the machine step's trace clause (1b)", lambda t: block(rd(t + "src/machine/am_machine.c"), "    if (machine->cpu.trace_pending) {", "        return status;\n    }\n"),
     "am_cpu_take_trace(&machine->cpu, &machine->memory)")
both("G the BEAM_WRITE route", lambda t: block(rd(t + "src/machine/am_memory.c"), "        if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE) {", "        }\n"),
     "am_bus_field_flop_write(memory->bus, (int)((value >> 15) & 1u));")
both("G the BEAM_WRITE admission", lambda t: block(rd(t + "src/machine/am_memory.c"), "    case AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE:", "break;"), "memory->timing == NULL")
both("G am_bus_field_flop_write", lambda t: func(rd(t + "src/machine/am_bus.c"), "am_bus_field_flop_write"), "am_timing_set_field_long(bus->timing, is_long)")
both("G the $02A decode row", lambda t: block(rd(t + "src/machine/am_chipset.c"), "    case 0x002Au:", "\n"), "AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE")
# the clause's place (spec F item 8): immediately after clause (1)'s zeroing, before the poll
for t, name in ((N, "the new machine's static machine_step"), (R, "the Reference's am_machine_step")):
    src = rd(t + "src/machine/am_machine.c")
    fn = func(src, "machine_step" if t == N else "am_machine_step")
    if t == N:
        fn = func(src[src.index("static am_status_t machine_step(am_machine_t *machine)\n{"):], "machine_step")
    z = fn.find("machine->bus.cpu_word_cycles = 0u;"); c = fn.find("if (machine->cpu.trace_pending) {"); p = fn.find("present = (level != 7u)")
    if 0 <= z < c < p and re.sub(r"/\*.*?\*/", "", fn[z + 34:c], flags=re.S).strip() == "":
        ok(f"F the trace clause in {name}: after clause (1)'s zeroing and before the poll, nothing between")
    else:
        bad(f"F the trace clause in {name} is not where spec F item 8 places it ({z}, {c}, {p})")
print("check_r0565_twins: " + ("PASS" if fail == 0 else "FAIL"))
sys.exit(fail)
PY
