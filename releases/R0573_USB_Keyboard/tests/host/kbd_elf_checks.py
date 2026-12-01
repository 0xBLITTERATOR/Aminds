# kbd_elf_checks.py - R0573 (spec usb_keyboard.md revision 5, KB-5.5, KB-12.5, KB-14.1 T-K-NAMES and T-DRAIN; ADR-0090 A3, ADR-0093): THE TWO ELF CHECKS OF THE KEYBOARD
# THAT ARE NOT THE K RANGE'S (tests/usb_worker_scan.py is). Subcommands:
#   names   T-K-NAMES (KB-5.5): N1 usb_kbd.o's undefined symbols name nothing of am_input_, am_disk_, am_machine, kbd_input_ (core 3 calls no function of the port, a model, the
#           menu or the bridge); N2 core 3's text names no uart0_ (the nine objects of core 3 hold no undefined uart0_ symbol; no function of the worker's range, of the K range or
#           of the six units' closure names uart0_ in a branch or an operand).
#   drain   T-DRAIN (KB-12.5): on the candidate ELF D1 kbd_input_poll references g_usb_cells (the wire's cell, an address inside it) and NOT uart0_getc_nb (no call of it, no
#           load of the UART0 data register, which is what its inlined body is under LTO); D2 no function of the candidate reads UART0's data register (uart0_getc_nb is referenced
#           nowhere: kbd_ingest_loop is not linked); on EVERY OFF image D3 kbd_input_poll reads UART0_DR (the inlined uart0_getc_nb) or calls it, holds no address in g_usb_cells (if
#           the image has the symbol) and neither of the wire's two forms (no ldar, no stlr), and no other function but kbd_ingest_loop references uart0_getc_nb; THE INSTRUCTION
#           FORMS (C10): D4 usbh_kbd_publish holds exactly one stlr, at least one ldar (the literal counts read at Gate 3 are below) and no exclusive or LSE instruction; D5
#           kbd_input_poll holds an ldar whose address is kbw.wr and an stlr whose address is kbr.rd (cells + 8,960 and + 9,600, usb_cells.h's _Static_asserts) and no exclusive or LSE.
#   --selftest plants the mutants (the three plain-instruction ones of KB-12.5 and more) and requires each to fail its rows and no other.
# Inputs (ELF mode): the candidate ELF (names: also its build directory's objects, --bdir), the OFF ELFs (--off, repeatable); fixture mode (no ELF): the cut listings in
# fixture_kbd_elf/ (made by `make-fixture` from the candidate and an OFF ELF; the rows are the same). Usage in the wrappers check_kbd_names.sh and check_kbd_drain.sh.
import os, re, subprocess, sys, copy, collections

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tests"))
import usb_worker_scan as S

NAMES_FORBID = re.compile(r"^(am_input_|am_disk_|am_machine|kbd_input_)")
# R0574 (spec usb_mouse_joystick.md MJ-11.1, MJ-13.1 T-K-NAMES; a dated note of Gate 3, 2026-11-29): usb_ptr.o's undefined symbols name, besides the above, nothing of the pointing model (am_pointing_) and nothing of
# core 0's two units (am_hid_descriptor_, am_pad_quirk_): the walk and the stored descriptor are core 0's (MJ-5.6). Applied only when the build directory carries usb_ptr.c.obj.
NAMES_FORBID_PTR = re.compile(r"^(am_input_|am_disk_|am_machine|kbd_input_|am_pointing_|am_hid_descriptor_|am_pad_quirk_)")
# R0576 (ADR-0090 A5.3, spec usb_other_pads.md OP-15.1 T-K-NAMES; RATIFIED by Francesco 2026-11-30; AMENDED BY NAME at R0576's Gate 3, 2026-12-01): on a usb-pad=on image (the build directory carries
# am_hid_select.c.obj) the walk is a K object, so usb_ptr.o may call am_hid_descriptor_ (A4.2's refusal lifted for this image only, as check_usb_worker.sh's K1); usb_ptr.o's, am_hid_select.o's and
# am_hid_descriptor.o's undefined symbols name nothing of the port, a model, the menu, the bridge, am_pad_quirk_. A usb-ptr image without the option reads NAMES_FORBID_PTR word for word.
NAMES_FORBID_PAD = re.compile(r"^(am_input_|am_disk_|am_machine|kbd_input_|am_pointing_|am_pad_quirk_)")
CELLS_KBW_WR, CELLS_KBR_RD = 8960, 9600                  # offsetof(usb_cells_t, kbw), offsetof(usb_cells_t, kbr): usb_cells.h's _Static_asserts (wr and rd are the first members)
UART0_DR = 0xFE201000                                    # uart0.c: UART0_BASE + 0
# the literal counts read from the candidate's disassembly at Gate 3 (KB-12.5: "written into the check as U5's literals are")
PUB_STLR, PUB_LDAR = 1, 1                                # usbh_kbd_publish: one stlr (kbw.wr), one ldar (kbr.rd)
FREE_STLR, FREE_LDAR = 0, 1                              # R0574: usbh_kbd_free: no stlr, one ldar (kbr.rd), read at Gate 3 on the usb-ptr candidate
POLL_STLR, POLL_LDAR = 1, 1                              # kbd_input_poll's wire body: one stlr (kbr.rd), one ldar (kbw.wr)
X8 = re.compile(r"^(ld[a]?xr[bh]?|st[l]?xr[bh]?|ld[a]?xp|st[l]?xp|cas[a-z]*|ldadd[a-z]*|swp[a-z]*|ldclr[a-z]*|ldset[a-z]*|ldeor[a-z]*|ldsmax[a-z]*|ldsmin[a-z]*|ldumax[a-z]*|ldumin[a-z]*)$")
LDAR = re.compile(r"^ldar[bh]?$")
STLR = re.compile(r"^stlr[bh]?$")


def tool(name, args):
    return subprocess.run([os.environ.get(name.upper(), "aarch64-none-elf-" + name)] + args, capture_output=True, text=True).stdout


def load_listing(dis_path, nm_path):
    F = S.parse_dis(open(dis_path, errors="replace").read())
    nm, types = [], {}
    for l in open(nm_path, errors="replace"):
        p = l.split()
        if len(p) == 4: nm.append((p[3], int(p[0], 16), int(p[1], 16))); types[p[3]] = p[2]
    return {"F": F, "nm": nm, "types": types}


def cow(J, f):
    if not J.get("_cow", {}).get(f):
        J["F"][f] = {k: (list(v) if k == "ins" else (dict(v) if k == "raw" else v)) for k, v in J["F"][f].items()}
        J.setdefault("_cow", {})[f] = True
    return J["F"][f]


def clone(I):
    return {k: (dict(v) if k == "F" else copy.deepcopy(v)) for k, v in I.items()}


def plant(J, f, op, ops, at=0):
    ins = cow(J, f)["ins"]
    ins.insert(at, (ins[at][0], op, ops)); return J


def replace_op(J, f, pred, newop, newops=None):
    ins = cow(J, f)["ins"]
    i = next(n for n, x in enumerate(ins) if pred(x))
    a, op, ops = ins[i]
    ins[i] = (a, newop, ops if newops is None else newops); return J


def drop(J, f, pred):
    ins = cow(J, f)["ins"]
    i = next(n for n, x in enumerate(ins) if pred(x)); del ins[i]; return J


# ------------------------------------------------------------------------------------------------------------------------ addresses
def effective(F, f):
    """{instruction address: [effective addresses]} of the memory accesses of f whose base an adrp formed (resolve's per-instruction reading)."""
    rec = {}
    ins = F[f]["ins"]
    for i, (a, op, ops) in enumerate(ins):
        if op == "adrp":
            m = re.match(r"(x\d+), ([0-9a-f]+)", ops)
            if m: S.resolve(ins, i, int(m.group(1)[1:]), int(m.group(2), 16), rec)
    return rec


def uart_reads(F, f):
    """True if f reads UART0's data register (the inlined uart0_getc_nb) or calls uart0_getc_nb: a literal built by mov/movz/movk (and add/sub from it) used as the base of a load."""
    for _, op, ops in F[f]["ins"]:
        if S.BRANCH.match(op):
            t, _ = S.target(ops)
            if t and S.base_name(t).startswith("uart0_getc_nb"): return True
    v = {}
    for _, op, ops in F[f]["ins"]:
        o = S.operands(ops)
        n = S.xreg(o[0]) if o and o[0][:1] in "xw" else None
        if op in ("movz", "mov") and len(o) == 2 and o[1].startswith("#") and n is not None:
            v[n] = S.num(o[1]) & 0xFFFFFFFFFFFFFFFF
        elif op == "movk" and n in v and len(o) >= 2:
            sh = int(re.search(r"lsl #(\d+)", ops).group(1)) if "lsl" in ops else 0
            v[n] = (v[n] & ~(0xFFFF << sh)) | (S.num(o[1]) << sh)
        elif op in ("add", "sub") and len(o) == 3 and o[2].startswith("#") and n is not None:
            s = S.xreg(o[1]) if o[1][:1] in "xw" else None
            if s in v and o[0][0] == "x": v[n] = v[s] + (S.num(o[2]) if op == "add" else -S.num(o[2]))
            else: v.pop(n, None)
        elif op.startswith("ld") and ops:
            m = re.search(r"\[(x\d+)(?:, #(-?(?:0x[0-9a-f]+|\d+)))?\]", ops)
            if m:
                b = int(m.group(1)[1:])
                if b in v and v[b] + (int(m.group(2), 0) if m.group(2) else 0) == UART0_DR: return True
            if n is not None: v.pop(n, None)
        elif n is not None and not op.startswith(("st", "cmp", "tst", "b", "cb", "tb", "cmn")):
            v.pop(n, None)
    return False


def in_cells(addr, nm):
    for n, a, s in nm:
        if n == "g_usb_cells": return a <= addr < a + s
    return False


# ------------------------------------------------------------------------------------------------------------------------ T-DRAIN
def drain_rows(cand, offs):
    """cand: {F, nm}; offs: {name: {F, nm}}. Returns {row: [problems]}."""
    R = {k: [] for k in ["D1", "D2", "D3", "D4", "D5"]}
    F, nm = cand["F"], cand["nm"]
    cells = next(((a, s) for n, a, s in nm if n == "g_usb_cells"), None)
    # D1, D2
    if "kbd_input_poll" not in F: R["D1"].append("kbd_input_poll is not in the candidate's listing")
    else:
        eff = effective(F, "kbd_input_poll")
        wire = sorted(a for l in eff.values() for a in l if cells and cells[0] <= a < cells[0] + cells[1])
        if not wire: R["D1"].append("kbd_input_poll holds no address inside g_usb_cells (the wire)")
        if uart_reads(F, "kbd_input_poll"): R["D1"].append("kbd_input_poll references uart0_getc_nb (it reads UART0's data register or calls it)")
    for f in sorted(F):
        if uart_reads(F, f): R["D2"].append("%s references uart0_getc_nb" % f)
    # D3: every OFF image
    for name, O in sorted(offs.items()):
        FO = O["F"]
        if "kbd_input_poll" not in FO: R["D3"].append("%s: kbd_input_poll is not in the listing" % name); continue
        if not uart_reads(FO, "kbd_input_poll"): R["D3"].append("%s: kbd_input_poll does not reference uart0_getc_nb" % name)
        ocells = next(((a, s) for n, a, s in O["nm"] if n == "g_usb_cells"), None)
        eff = effective(FO, "kbd_input_poll")
        if ocells and any(ocells[0] <= a < ocells[0] + ocells[1] for l in eff.values() for a in l): R["D3"].append("%s: kbd_input_poll holds an address inside g_usb_cells" % name)
        for _, op, ops in FO["kbd_input_poll"]["ins"]:
            if LDAR.match(op) or STLR.match(op): R["D3"].append("%s: kbd_input_poll holds %s (a wire form)" % (name, op)); break
        for f in sorted(FO):
            if f != "kbd_input_poll" and uart_reads(FO, f) and not S.base_name(f).startswith("kbd_ingest_loop"): R["D3"].append("%s: %s references uart0_getc_nb (only kbd_ingest_loop may)" % (name, f))
        for n, a, s in O["nm"]:
            if n.startswith(("usbh_kbd_", "usbh_ptr_")) or n in ("usb_kbd_cells",): R["D3"].append("%s: the symbol %s is in an OFF image" % (name, n))
    # D4: the publication
    if "usbh_kbd_publish" not in F: R["D4"].append("usbh_kbd_publish is not in the candidate's listing (a noinline function by that name, KB-12.5)")
    else:
        ins = F["usbh_kbd_publish"]["ins"]
        st = sum(1 for _, op, _o in ins if STLR.match(op)); ld = sum(1 for _, op, _o in ins if LDAR.match(op))
        if st != PUB_STLR: R["D4"].append("usbh_kbd_publish holds %d stlr (exactly %d)" % (st, PUB_STLR))
        if ld < 1 or ld != PUB_LDAR: R["D4"].append("usbh_kbd_publish holds %d ldar (the literal is %d, at least one)" % (ld, PUB_LDAR))
        for _, op, ops in ins:
            if X8.match(op): R["D4"].append("usbh_kbd_publish: %s" % op)
    # D4 (R0574, spec MJ-8.3 (5), MJ-11.5; a dated note of Gate 3, 2026-11-29): with the pointing option the publisher is a GLOBAL symbol (nm type T) and one row is added, usbh_kbd_free: no stlr, at least one ldar,
    # no exclusive or LSE instruction (it reads rd and nothing else). Present only in a usb-ptr image (the R0573 candidate has no such function; the row is then not read).
    if "usbh_kbd_free" in F:
        gl = cand.get("types", {})
        for fn in ("usbh_kbd_publish", "usbh_kbd_free", "usbh_kbd_stage_guard"):
            if gl and gl.get(fn) != "T": R["D4"].append("%s is not a global symbol (nm type %s)" % (fn, gl.get(fn)))
        ins = F["usbh_kbd_free"]["ins"]
        st = sum(1 for _, op, _o in ins if STLR.match(op)); ld = sum(1 for _, op, _o in ins if LDAR.match(op))
        if st != FREE_STLR: R["D4"].append("usbh_kbd_free holds %d stlr (exactly %d)" % (st, FREE_STLR))
        if ld < 1 or ld != FREE_LDAR: R["D4"].append("usbh_kbd_free holds %d ldar (the literal is %d, at least one)" % (ld, FREE_LDAR))
        for _, op, ops in ins:
            if X8.match(op): R["D4"].append("usbh_kbd_free: %s" % op)
    # D5: the drain
    if "kbd_input_poll" in F:
        ins = F["kbd_input_poll"]["ins"]
        eff = effective(F, "kbd_input_poll")
        ld = [a for a, op, _o in ins if LDAR.match(op)]; st = [a for a, op, _o in ins if STLR.match(op)]
        if not cells: R["D5"].append("g_usb_cells is not in the symbol table")
        else:
            if not any(cells[0] + CELLS_KBW_WR in eff.get(a, []) for a in ld): R["D5"].append("kbd_input_poll holds no ldar of kbw.wr (cells + %d)" % CELLS_KBW_WR)
            if not any(cells[0] + CELLS_KBR_RD in eff.get(a, []) for a in st): R["D5"].append("kbd_input_poll holds no stlr of kbr.rd (cells + %d)" % CELLS_KBR_RD)
        if len(ld) != POLL_LDAR: R["D5"].append("kbd_input_poll holds %d ldar (the literal is %d)" % (len(ld), POLL_LDAR))
        if len(st) != POLL_STLR: R["D5"].append("kbd_input_poll holds %d stlr (the literal is %d)" % (len(st), POLL_STLR))
        for _, op, ops in ins:
            if X8.match(op): R["D5"].append("kbd_input_poll: %s" % op)
    return R


DTITLE = {"D1": "the candidate's kbd_input_poll references g_usb_cells (the wire) and not uart0_getc_nb",
          "D2": "no function of the candidate references uart0_getc_nb (kbd_ingest_loop is not linked)",
          "D3": "every OFF image: kbd_input_poll references uart0_getc_nb, no wire symbol or form; elsewhere only kbd_ingest_loop references it",
          "D4": "usbh_kbd_publish: exactly one stlr, the literal ldar count, no exclusive or LSE",
          "D5": "kbd_input_poll: an ldar of kbw.wr and an stlr of kbr.rd (at the cells' offsets), the literal counts, no exclusive or LSE"}


def drain_selftest(cand, offs):
    fails = 0
    base = drain_rows(clone(cand), clone_offs(offs))
    if any(base.values()):
        print("  [FAIL] selftest: the identity case does not pass: %s" % {k: v[:1] for k, v in base.items() if v}); return 1
    print("  [PASS] selftest: the identity case passes (the candidate and %d OFF image(s))" % len(offs))
    off1 = sorted(offs)[0] if offs else None
    def on_off(fn):
        def m(C, O):
            fn(O[off1]); return C, O
        return m
    def on_c(fn):
        def m(C, O):
            fn(C); return C, O
        return m
    M = [
        ("a plain str replacing the stlr of wr in usbh_kbd_publish (KB-12.5)", {"D4"}, on_c(lambda C: replace_op(C, "usbh_kbd_publish", lambda x: STLR.match(x[1]), "str"))),
        ("a plain ldr replacing the ldar of wr in kbd_input_poll (KB-12.5)", {"D5"}, on_c(lambda C: replace_op(C, "kbd_input_poll", lambda x: LDAR.match(x[1]), "ldr"))),
        ("a plain str replacing the stlr of rd in kbd_input_poll (KB-12.5)", {"D5"}, on_c(lambda C: replace_op(C, "kbd_input_poll", lambda x: STLR.match(x[1]), "str"))),
        ("a plain ldr replacing the ldar of rd in usbh_kbd_publish", {"D4"}, on_c(lambda C: replace_op(C, "usbh_kbd_publish", lambda x: LDAR.match(x[1]), "ldr"))),
        ("a second stlr in usbh_kbd_publish", {"D4"}, on_c(lambda C: plant(C, "usbh_kbd_publish", "stlr", "w1, [x5]", 5))),
    ] + ([
        # R0574 (MJ-8.3 (5), MJ-11.5): the row of usbh_kbd_free, present in a usb-ptr candidate only
        ("an stlr planted in usbh_kbd_free (it must not store)", {"D4"}, on_c(lambda C: plant(C, "usbh_kbd_free", "stlr", "w1, [x5]", 0))),
        ("a plain ldr replacing the ldar of rd in usbh_kbd_free", {"D4"}, on_c(lambda C: replace_op(C, "usbh_kbd_free", lambda x: LDAR.match(x[1]), "ldr"))),
        ("an ldaxr in usbh_kbd_free", {"D4"}, on_c(lambda C: plant(C, "usbh_kbd_free", "ldaxr", "w0, [x1]", 0))),
        ("usbh_kbd_publish a local symbol (nm type t)", {"D4"}, on_c(lambda C: C["types"].update({"usbh_kbd_publish": "t"}) or C)),
    ] if "usbh_kbd_free" in cand["F"] else []) + [
        ("an ldaxr in usbh_kbd_publish", {"D4"}, on_c(lambda C: plant(C, "usbh_kbd_publish", "ldaxr", "w0, [x1]", 5))),
        ("an stxr in kbd_input_poll", {"D5"}, on_c(lambda C: plant(C, "kbd_input_poll", "stxr", "w0, w1, [x2]", 5))),
        ("a bl uart0_getc_nb in the candidate's kbd_input_poll", {"D1", "D2"}, on_c(lambda C: plant(C, "kbd_input_poll", "bl", "0 <uart0_getc_nb>", 0))),
        ("the candidate's kbd_input_poll no longer addresses g_usb_cells (the cell is elsewhere in the symbol table)", {"D1", "D5"},
         on_c(lambda C: C.__setitem__("nm", [(n, a + 0x100000 if n == "g_usb_cells" else a, s) for n, a, s in C["nm"]]))),
        ("a bl uart0_getc_nb in another function of the candidate", {"D2"}, on_c(lambda C: plant(C, "usbh_kbd_publish", "bl", "0 <uart0_getc_nb>", 0))),
        ("an OFF kbd_input_poll with an stlr (a wire form)", {"D3"}, on_off(lambda O: plant(O, "kbd_input_poll", "stlr", "w0, [x1]", 5))),
        ("an OFF kbd_input_poll without its UART body (the literal's movk dropped)", {"D3"}, on_off(lambda O: drop(O, "kbd_input_poll", lambda x: x[1] == "movk" and "0xfe20" in x[2]))),
        ("an OFF image whose other function calls uart0_getc_nb", {"D3"}, on_off(lambda O: plant(O, next(f for f in O["F"] if f.startswith("uart0_putc")), "bl", "0 <uart0_getc_nb>", 0))),
    ]
    for name, want, mut in M:
        C, O = clone(cand), clone_offs(offs)
        C, O = mut(C, O)
        R = drain_rows(C, O); got = {k for k, v in R.items() if v}
        ok = got == want
        print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, sorted(want), "" if ok else " (got %s)" % sorted(got)))
        fails += not ok
    print("selftest: %d of %d mutants fail exactly their rows%s" % (len(M) - fails, len(M), "" if not fails else "; %d not as declared" % fails))
    return fails


def clone_offs(offs):
    return {k: clone(v) for k, v in offs.items()}


# ------------------------------------------------------------------------------------------------------------------------ T-K-NAMES
def names_rows(N):
    """N: {"kbd_undef": [names], "undef": {object: [names]}, "F": listing, "core3": [function names]}"""
    R = {"N1": [], "N2": []}
    for n in N["kbd_undef"]:
        if NAMES_FORBID.match(n): R["N1"].append("usb_kbd.o has the undefined symbol %s" % n)
    for n in N.get("ptr_undef", []):                                  # R0574: usb_ptr.o, when the image has it
        if (NAMES_FORBID_PAD if N.get("pad") else NAMES_FORBID_PTR).match(n): R["N1"].append("usb_ptr.o has the undefined symbol %s" % n)   # R0576: the pad image's list
    for o in ("am_hid_select.c", "am_hid_descriptor.c") if N.get("pad") else ():      # R0576: the two new K objects
        for n in N["undef"].get(o, []):
            if NAMES_FORBID_PAD.match(n): R["N1"].append("%s.obj has the undefined symbol %s" % (o, n))
    for o, l in sorted(N["undef"].items()):
        for n in l:
            if n.startswith("uart0_"): R["N2"].append("%s has the undefined symbol %s" % (o, n))
    for f in N["core3"]:
        if f.startswith("uart0_"): R["N2"].append("the function %s is in core 3's range" % f)
        for _, op, ops in N["F"][f]["ins"]:
            if re.search(r"<uart0_", ops): R["N2"].append("%s names %s" % (f, ops)); break
    return R


NTITLE = {"N1": "usb_kbd.o's (and, in a usb-ptr image, usb_ptr.o's: also am_pointing_, am_hid_descriptor_, am_pad_quirk_; in a usb-pad image usb_ptr.o's, am_hid_select.o's and am_hid_descriptor.o's: also am_pointing_, am_pad_quirk_) undefined symbols name nothing of am_input_, am_disk_, am_machine, kbd_input_ (core 3 calls nothing of the port, the models, the menu, the bridge)",
          "N2": "core 3's text names no uart0_ (the nine objects' undefined symbols; the worker's and the K range's functions)"}


def names_selftest(N):
    fails = 0
    base = names_rows(copy.deepcopy(N))
    if any(base.values()):
        print("  [FAIL] selftest: the identity case does not pass: %s" % {k: v[:1] for k, v in base.items() if v}); return 1
    print("  [PASS] selftest: the identity case passes (%d functions in core 3's range)" % len(N["core3"]))
    def kbd_add(sym):
        def m(J): J["kbd_undef"].append(sym); return J
        return m
    def obj_add(o, sym):
        def m(J): J["undef"][o].append(sym); return J
        return m
    def planted(J):
        f = next(f for f in J["core3"] if f.startswith("usbh_kbd_"))
        J["F"] = dict(J["F"]); J["F"][f] = dict(J["F"][f]); J["F"][f]["ins"] = [(J["F"][f]["ins"][0][0], "bl", "0 <uart0_putc>")] + list(J["F"][f]["ins"]); return J
    def ptr_add(sym):
        def m(J): J["ptr_undef"].append(sym); return J
        return m
    M = [("usb_kbd.o undefined am_input_bridge_byte", {"N1"}, kbd_add("am_input_bridge_byte")),
         ("usb_kbd.o undefined am_disk_select_event", {"N1"}, kbd_add("am_disk_select_event")),
         ("usb_kbd.o undefined am_machine_step", {"N1"}, kbd_add("am_machine_step")),
         ("usb_kbd.o undefined kbd_input_poll", {"N1"}, kbd_add("kbd_input_poll")),
         ("usb_enum.c.obj undefined uart0_puts", {"N2"}, obj_add("usb_enum.c", "uart0_puts")),
         ("a bl uart0_putc in a K-range function", {"N2"}, planted)]
    if "ptr_undef" in N:                                              # R0574's mutants (MJ-13.1): usb_ptr.o names nothing of the port, a model, the menu, the bridge, core 0's two units
        M += [("usb_ptr.o undefined am_input_bridge_byte", {"N1"}, ptr_add("am_input_bridge_byte")),
              ("usb_ptr.o undefined am_pointing_post", {"N1"}, ptr_add("am_pointing_post")),
              ("usb_ptr.o undefined am_disk_menu_host", {"N1"}, ptr_add("am_disk_menu_host")),
              # R0576 (amended by name 2026-12-01): on a usb-pad=on image the walk is a K object: this mutant is INVERTED there (an expected empty set), as check_usb_worker.sh's MK1e
              ("usb_ptr.o undefined am_hid_descriptor_walk" + (" - INVERTED on the pad image: no finding" if N.get("pad") else ""), set() if N.get("pad") else {"N1"}, ptr_add("am_hid_descriptor_walk")),
              ("usb_ptr.o undefined am_pad_quirk_cpro", {"N1"}, ptr_add("am_pad_quirk_cpro")),
              ("usb_ptr.c.obj undefined uart0_puts", {"N2"}, obj_add("usb_ptr.c", "uart0_puts")),
              ("am_pad_report.c.obj undefined uart0_putc", {"N2"}, obj_add("am_pad_report.c", "uart0_putc"))]
    if N.get("pad"):                                                  # R0576's mutants (OP-15.1 T-K-NAMES): the two new K objects name nothing of the port, a model, the menu, the bridge, am_pad_quirk_
        M += [("am_hid_select.c.obj undefined am_pad_quirk_cpro", {"N1"}, obj_add("am_hid_select.c", "am_pad_quirk_cpro")),
              ("am_hid_select.c.obj undefined am_input_bridge_byte", {"N1"}, obj_add("am_hid_select.c", "am_input_bridge_byte")),
              ("am_hid_descriptor.c.obj undefined am_pointing_post", {"N1"}, obj_add("am_hid_descriptor.c", "am_pointing_post")),
              ("usb_ptr.o undefined am_pad_quirk_cpro on the pad image", {"N1"}, ptr_add("am_pad_quirk_cpro")),
              ("am_hid_select.c.obj undefined uart0_puts", {"N2"}, obj_add("am_hid_select.c", "uart0_puts"))]
    for name, want, mut in M:
        R = names_rows(mut(copy.deepcopy(N))); got = {k for k, v in R.items() if v}
        ok = got == want
        print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, sorted(want), "" if ok else " (got %s)" % sorted(got)))
        fails += not ok
    print("selftest: %d of %d mutants fail exactly their rows%s" % (len(M) - fails, len(M), "" if not fails else "; %d not as declared" % fails))
    return fails


NINE = ["usb_worker.c", "usb_xhci.c", "usb_enum.c", "usb_hub.c", "usb_kbd.c", "am_hid_report.c", "am_kbd_state.c", "am_packetizer.c", "am_hid_mount.c"]


def names_from_elf(elf, bdir):
    dis_p, nm_p = tool("objdump", ["-d", elf]), tool("nm", ["-S", elf])
    tmp = os.environ.get("TMPDIR", "/tmp")
    import tempfile
    with tempfile.TemporaryDirectory(dir=tmp) as d:
        open(d + "/dis", "w").write(dis_p); open(d + "/nm", "w").write(nm_p)
        L = load_listing(d + "/dis", d + "/nm")
        I = S.load(d + "/dis", d + "/nm", bdir, ROOT, os.path.join(ROOT, "src/hal/rpi4/smp_entry.S"), bdir)
    F = L["F"]
    rng = S.reach(F, "usbh_worker_step", I["kext"])
    kr, _, _ = S.k_closure(F, I["K"], [e for e in S.K_ENTRIES if e in F])
    core3 = sorted(rng | kr)
    objp = {}
    for root, _, files in os.walk(bdir):
        for fn in files:
            if fn.endswith(".c.obj") and fn[:-4] in NINE: objp[fn[:-4]] = os.path.join(root, fn)
    allobj = {}
    for root, _, files in os.walk(bdir):
        for fn in files:
            if fn.endswith(".c.obj"): allobj[fn[:-4]] = os.path.join(root, fn)
    if "usb_ptr.c" in allobj:                                                     # R0574: the three objects of the pointing tenant, when the build has them
        for fn in ("usb_ptr.c", "am_mouse_report.c", "am_pad_report.c"): objp[fn] = allobj[fn]
    pad = "usb_ptr.c" in allobj and "am_hid_select.c" in allobj                  # R0576: the two new K objects of a usb-pad=on image
    if pad:
        for fn in ("am_hid_select.c", "am_hid_descriptor.c"): objp[fn] = allobj[fn]
    undef = {u: [l.split()[-1] for l in tool("nm", ["-u", p]).splitlines() if l.strip()] for u, p in objp.items()}
    missing = [u for u in NINE if u not in undef]
    if missing: raise SystemExit("[FAIL] objects missing from %s: %s" % (bdir, missing))
    N = {"kbd_undef": undef["usb_kbd.c"], "undef": undef, "F": {f: {"ins": F[f]["ins"]} for f in core3}, "core3": core3}
    if "usb_ptr.c" in undef: N["ptr_undef"] = undef["usb_ptr.c"]
    if pad: N["pad"] = True                                                       # R0576
    return N


def main():
    a = sys.argv[1:]
    if not a: print("usage: kbd_elf_checks.py names|drain|make-fixture ..."); return 2
    cmd, a = a[0], a[1:]
    st = "--selftest" in a; a = [x for x in a if x != "--selftest"]
    def opt(name, multi=False):
        vals = []
        while name in a:
            k = a.index(name); vals.append(a[k + 1]); del a[k:k + 2]
        return vals if multi else (vals[0] if vals else None)
    fx = os.path.join(HERE, "fixture_kbd_elf")
    fxo = opt("--fx")                       # R0574: another fixture directory (releases/R0574_USB_Mouse_Joystick/tests/host/fixture_ptr_elf, made by make-fixture from the usb-ptr candidate)
    if fxo: fx = fxo
    if cmd == "names":
        bdir = opt("--bdir"); elf = a[0] if a else None
        if elf:
            N = names_from_elf(elf, bdir); what = elf
        else:
            N = eval_fixture(os.path.join(fx, "names.py")); what = "the fixture (%s/)" % os.path.basename(fx)
            N["F"] = {f: {"ins": [(0, op, ops) for op, ops in ins]} for f, ins in N["F"].items()}
        print("=== R0573 check_kbd_names.sh (T-K-NAMES, KB-5.5) on %s%s ===" % (what, ", selftest" if st else ""))
        if st: return 1 if names_selftest(N) else 0
        R = names_rows(N); bad = 0
        for k in ("N1", "N2"):
            print("  [%s] %s %s%s" % ("FAIL" if R[k] else "PASS", k, NTITLE[k], (": " + "; ".join(R[k][:3])) if R[k] else "")); bad += bool(R[k])
        return 1 if bad else 0
    if cmd == "drain":
        offs_p = opt("--off", True); elf = a[0] if a else None
        offs = {}
        if elf:
            import tempfile
            with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR", "/tmp")) as d:
                def one(p, tag):
                    open(d + "/" + tag + ".dis", "w").write(tool("objdump", ["-d", p])); open(d + "/" + tag + ".nm", "w").write(tool("nm", ["-S", p]))
                    return load_listing(d + "/" + tag + ".dis", d + "/" + tag + ".nm")
                cand = one(elf, "cand")
                for k, p in enumerate(offs_p): offs[os.path.basename(os.path.dirname(os.path.abspath(p))) or "off%d" % k] = one(p, "off%d" % k)
            what = "%s and %d OFF image(s)" % (elf, len(offs))
        else:
            cand, offs = eval_fixture(os.path.join(fx, "drain_cand.py")), {"fixture-off": eval_fixture(os.path.join(fx, "drain_off.py"))}
            for L in [cand] + list(offs.values()):
                L["F"] = {f: {"ins": [(0 if not x else x[0], x[1], x[2]) for x in d["ins"]], "raw": {}} for f, d in L["F"].items()}
            what = "the fixture (%s/)" % os.path.basename(fx)
        print("=== R0573 check_kbd_drain.sh (T-DRAIN, KB-12.5) on %s%s ===" % (what, ", selftest" if st else ""))
        if st: return 1 if drain_selftest(cand, offs) else 0
        R = drain_rows(cand, offs); bad = 0
        for k in ("D1", "D2", "D3", "D4", "D5"):
            print("  [%s] %s %s%s" % ("FAIL" if R[k] else "PASS", k, DTITLE[k], (": " + "; ".join(R[k][:3])) if R[k] else "")); bad += bool(R[k])
        return 1 if bad else 0
    if cmd == "make-fixture":
        return make_fixture(a)
    print("usage: kbd_elf_checks.py names|drain|make-fixture ..."); return 2


def eval_fixture(path):
    import ast
    return ast.literal_eval(open(path).read())


def make_fixture(a):
    """make-fixture <candidate ELF> <OFF ELF> <candidate build dir (CMakeFiles/aminds_rpi4_boot.dir)> <out dir>: the cut listings the rows read when no ELF is given."""
    elf, off, bdir, out = a
    import tempfile
    os.makedirs(out, exist_ok=True)
    def listing(p, tag, d):
        open(d + "/" + tag + ".dis", "w").write(tool("objdump", ["-d", p])); open(d + "/" + tag + ".nm", "w").write(tool("nm", ["-S", p]))
        return load_listing(d + "/" + tag + ".dis", d + "/" + tag + ".nm")
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR", "/tmp")) as d:
        C, O = listing(elf, "c", d), listing(off, "o", d)
        N = names_from_elf(elf, bdir)
    def cut(L, keep):
        keep = set(keep)
        return {"F": {f: {"ins": [(a, op, ops) for a, op, ops in L["F"][f]["ins"]]} for f in L["F"] if f in keep}, "nm": [x for x in L["nm"] if x[0] in ("g_usb_cells", "usbh_state", "usbh_dma") or x[0] in keep],
                "types": {n: t for n, t in L["types"].items() if n in keep}}
    cc = cut(C, ["kbd_input_poll", "usbh_kbd_publish"] + [f for f in ("usbh_kbd_free", "usbh_kbd_stage_guard") if f in C["F"]])
    oo = cut(O, ["kbd_input_poll"] + [f for f in O["F"] if f.startswith(("uart0_putc", "uart0_tx_flush"))])
    open(out + "/drain_cand.py", "w").write(repr(cc) + "\n"); open(out + "/drain_off.py", "w").write(repr(oo) + "\n")
    N["F"] = {f: [(op, ops) for _, op, ops in d["ins"] if "<" in ops] for f, d in N["F"].items()}      # N2 reads the symbolic operands only
    open(out + "/names.py", "w").write(repr(N) + "\n")
    print("fixture written to %s" % out); return 0


if __name__ == "__main__":
    sys.exit(main())
