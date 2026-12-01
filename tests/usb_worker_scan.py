# usb_worker_scan.py - R0568 (ADR-0090 D4 U1-U12, RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; spec revision 5, 5.3) - THE
# RULE SET OF CORE 3's USB WORKER, read on the linked ELF's disassembly (aarch64-none-elf-objdump -d), its symbol table (nm -S), the four
# worker objects (nm, objdump -h) and the sources. The den and flip scans' form (tests/den_worker_scan.py, tests/flip_worker_scan.py).
#   the RANGE    every function reachable from usbh_worker_step by direct branches (b, bl, b.cond, cbz/cbnz, tbz/tbnz), clone suffixes
#                (.constprop.N, .isra.N, .part.N, .cold) kept as the symbols they are;
#   the ASSEMBLY the functions named smp_usb_worker and uw_* (smp_usb_worker.S's labels).
#   U1  smp_entry.S preprocessed with -DAM_CORES=1 -DAM_CORES_FLIP=1 -DAM_CORES_USB=1: smp_idle's first six instructions are cmp x21, #1;
#       b.eq smp_den_worker; cmp x21, #2; b.eq smp_flip_worker; cmp x21, #3; b.eq smp_usb_worker, then the unchanged loop (wfe, ldr, add,
#       str, b smp_idle); without AM_CORES_USB the file equals its pre-R0568 text (the AM_CORES_USB block taken out, the base's text); in
#       the ELF smp_idle branches to smp_usb_worker exactly once.
#   U2  the assembly's control-flow skeleton (5.2): the paint loop, the descriptor wait, the start test, the loop, the idle, uw_go's block
#       not read (U5's); file-wide: exactly one bl, to usbh_worker_step, every branch target a label of the file.
#   U3  every branch target leaving its function, in the range, begins usbh_ and is defined in one of the four objects; no memset, memcpy,
#       __aarch64_* in the range.
#   U4  the four units' #include lines within D4 U4's set; no forbidden prefix; no const object of static storage, no string literal, no
#       automatic aggregate with a non-zero constant initialiser, no zero-initialised automatic aggregate above 16 bytes; every .rodata*
#       section of the four objects of size 0.
#   U5  in the range every mrs reads cntpct_el0 or cntfrq_el0, no msr; the assembly's block from uw_go's b.ne to uw_loop is exactly the
#       seven instructions of 5.2 (literals FIXED here, objdump's trailing comment stripped); no other system register in the assembly.
#   U6  no svc, hvc, smc, sev, sevl, wfi in the range or the assembly; no wfe in the range; wfe in the assembly only at uw_loop and
#       uw_idle; no br, blr in the range.
#   U7  every dc in the range is cvac or civac and lies in usbh_hw_clean or usbh_hw_civac; no ic, tlbi, at.
#   U8  no exclusive or LSE instruction (and their byte, half-word and pair forms) in the range or the assembly.
#   U9  no adrp page and no movz/movk-built literal in [0xFC000000, 0x100000000) in the range or the assembly.
#   U10 every adrp of the range (with its add or load/store offset) lies inside [sym, sym + size] of usbh_dma or usbh_state (nm -S); one in
#       U9's window is U9's; usbh_dma % 65536 == 0, usbh_state % 128 == 0.
#   U11 A SUMMARY RULE: no uart0_ symbol in the range; no msr daif*, no __bss_*, mmu_enable or build_tables reference in the range; the four
#       units name no uart0_.
#   U12 the largest sum of frames (sub sp, sp, #N; stp/str ..., [sp, #-N]!) along any path of the reachable call tree (a DAG: recursion
#       FAILS) <= 4,096.
# R0573 (ADR-0090 AMENDMENT A3, RATIFIED by Francesco 2026-11-26; spec usb_keyboard.md KB-5.2, KB-5.3, KB-5.7, KB-12.5): THE WORKER RANGE ENDS AT ANY CALL TO AN EXTERN
# usbh_kbd_* FUNCTION (U3, U6, U10, U12 and the rest read it as written, over the worker's functions), and THE K RANGE - the closure of the eight entry points over direct
# branches and K8's literal indirect-target table - is read by K1-K8 and the three clauses of THE EXCEPTION (X1 the leaf, X2 the object, X3 no store: own check ids), on
# the same ELF. K9 is the self-test. The K rows run when the build directory carries usb_kbd.c.obj (--bdir): a USB-host image without the keyboard prints them SKIPPED.
#   K1  closed call graph: every direct target leaving a function of the K range is in usb_kbd.o, the four unit objects, am_keymap_modifier, or the closed list of six
#       worker functions (written LITERALLY below); usbh_dead is called only from usbh_kbd_mount/unmount/report and never from usbh_kbd_dead's closure; no memset,
#       memcpy, __aarch64_*; the extern functions of usb_kbd.o are exactly the eight entry points.
#   K2  blr xN and br xN (N != 30) only in the unit objects, at a LITERAL count per function (read at Gate 3, see K2_COUNT); none in usb_kbd.o nor am_keymap_modifier.
#   K3  the .text addresses formed in the K range are exactly the four usbh_kbd_cb_* statics, formed in usbh_kbd_init and nowhere else.
#   K4  .rodata*, .data*, .bss* of size 0 in usb_kbd.o and the four unit objects; the glue's and the units' includes and names.
#   K5  the five objects' compile commands (build.make + flags.make) carry the six flags; am_keymap.c carries -fno-lto.
#   K6  U5, U7, U8, U9, U11 over the K range.
#   K7  every adrp of the K range (resolved: page + the lo12 of the consumers) lies in usbh_state or usbh_dma, or is K3's, EXCEPT the one of the exception.
#   K8  the call graph of the union (direct branches + K8's literal target table) is acyclic and its heaviest frame path from usbh_worker_step is <= 4,096 bytes.
#   X1  am_keymap_modifier is a LEAF.  X2  k_modifiers is one 8-byte read-only object.  X3  am_keymap_modifier holds no store and no atomic (mnemonic prefix st, ld<op>, cas, swp).
# --selftest plants one mutant per rule (MU1-MU12, MU4b, MU4c, MU5a-MU5d, MU6a, MU6b, MU10b) in an in-memory copy of the inputs and requires
# its named rule AND NO OTHER to fail (MU11: exactly {U3, U11}); the unmodified input must pass.
# usage: usb_worker_scan.py <dis> <nm-S> <objs-dir> <src-root> <base-smp_entry.S> [--selftest]
#   <objs-dir> holds usb_worker.c.obj ... usb_hub.c.obj with "<name>.nm" (nm) and "<name>.h" (objdump -h) beside them, or the objects;
#   <base-smp_entry.S> the pre-R0568 text of smp_entry.S (git show <base>:src/hal/rpi4/smp_entry.S).
import os, re, subprocess, sys, collections, copy

UNITS = ["usb_worker.c", "usb_xhci.c", "usb_enum.c", "usb_hub.c"]
CLONE = re.compile(r"(\.(constprop|isra|part|cold|lto_priv)(\.[0-9]+)?)+$")
BRANCH = re.compile(r"^(b|bl|b\.[a-z]+|cbz|cbnz|tbz|tbnz)$")


def parse_dis(text):
    F, order, cur = collections.OrderedDict(), [], None
    for l in text.split("\n"):
        m = re.match(r"^([0-9a-f]+) <(.+)>:$", l.strip())
        if m:
            cur = m.group(2); F[cur] = {"addr": int(m.group(1), 16), "ins": []}; continue
        m = re.match(r"^\s*([0-9a-f]+):\s+(?:([0-9a-f]{8})\s+)?(\S+)\s*(.*)$", l)
        if m and cur:
            ops = re.sub(r"\s*//.*$", "", m.group(4)).strip()
            op = {"b.cs": "b.hs", "b.cc": "b.lo"}.get(m.group(3), m.group(3))   # objdump's aliases of the conditions 5.2 names
            F[cur]["ins"].append((int(m.group(1), 16), op, ops))
            if m.group(2): F[cur].setdefault("raw", {})[int(m.group(1), 16)] = int(m.group(2), 16)
    return F


def target(ops):
    m = re.search(r"([0-9a-f]+) <([^>+]+)(\+0x([0-9a-f]+))?>", ops)
    return (m.group(2), int(m.group(1), 16)) if m else (None, None)


def reach(F, root, stop=frozenset()):   # stop: R0573 - the extern usbh_kbd_* functions END the worker's range (ADR-0090 A3; KB-5.2): the call is a branch out of it, K1's
    seen, todo = set(), [root]
    while todo:
        f = todo.pop()
        if f in seen or f not in F: continue
        seen.add(f)
        for _, op, ops in F[f]["ins"]:
            if BRANCH.match(op):
                t, _ = target(ops)
                if t and t != f and t not in stop and t.startswith(("usbh_", "uw_", "smp_usb_worker")): todo.append(t)   # a branch out of the units is U3's (not followed)
    return seen


def strip_c(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    return re.sub(r"//[^\n]*", "", s)


# ---------------------------------------------------------------------------------------------------------------------------------------------------------------
# R0573: THE K RANGE (ADR-0090 A3, K1-K8, THE EXCEPTION X1-X3). Literals below are READ AT GATE 3 from the units' source and from the candidate ELF and written here, as
# U5's constants are (KB-5.3 K1, K2, K8): a change of a unit, of the glue or of a flag changes a literal HERE, by a dated note, never silently.
# ---------------------------------------------------------------------------------------------------------------------------------------------------------------
KROWS = ["K1", "K2", "K3", "K4", "K5", "K6", "K7", "K8", "X1", "X2", "X3"]
K_ENTRIES = ["usbh_kbd_init", "usbh_kbd_mount", "usbh_kbd_unmount", "usbh_kbd_report", "usbh_kbd_dead", "usbh_kbd_arm_ok", "usbh_kbd_hold_poll", "usbh_kbd_led_byte"]
K_CBS = ["usbh_kbd_cb_key", "usbh_kbd_cb_host", "usbh_kbd_cb_emit", "usbh_kbd_cb_tx"]
# K1's CLOSED list of six worker functions, each with its reason (KB-5.3): usbh_log (the KBT and KBSTAGE notes), usbh_job_push and usbh_job_queued (the LED job), usbh_pipe_arm
# (the arm), usbh_buf8 (the report copy), usbh_dead (the stage guard).
K_SIX = ["usbh_log", "usbh_job_push", "usbh_job_queued", "usbh_pipe_arm", "usbh_buf8", "usbh_dead"]
K_DEAD_CALLERS = ["usbh_kbd_mount", "usbh_kbd_unmount", "usbh_kbd_report"]          # usbh_dead is called only from these three (K1)
K_EXC_FN, K_EXC_OBJ, K_EXC_SIZE = "am_keymap_modifier", "k_modifiers", 8
# K2: the literal count of calls through pointers (blr xN, br xN with N != 30) per ELF function, read at Gate 3 from the linked candidate (the source has one per call site:
# am_hid_report.c diff_modifiers 2 sites, emit_usage 2, am_kbd_state.c emit 1 (inlined into the five am_kbd_mcu_* that call it: key 3 call sites of emit, host 1, attached 1,
# detached 1), am_packetizer.c am_packetizer_send 1; -O3 unrolls and inlines them: diff_modifiers 7, feed 6, packetizer 2). Any other function of the K range: 0.
K2_COUNT = {"am_hid_report_feed": 6, "diff_modifiers": 7, "am_kbd_mcu_key": 3, "am_kbd_mcu_host": 1, "am_kbd_mcu_attached": 1, "am_kbd_mcu_detached": 1, "am_packetizer_send": 2}
# K8's literal TARGET-SET table (the glue's source read once at Gate 3, pinned by T-KBD's tagging fakes): the callbacks each indirect site can reach.
K8_TARGETS = {"am_hid_report_feed": ["usbh_kbd_cb_key", "usbh_kbd_cb_host"], "diff_modifiers": ["usbh_kbd_cb_key"],
              "am_kbd_mcu_key": ["usbh_kbd_cb_emit"], "am_kbd_mcu_host": ["usbh_kbd_cb_emit"], "am_kbd_mcu_attached": ["usbh_kbd_cb_emit"], "am_kbd_mcu_detached": ["usbh_kbd_cb_emit"],
              "am_packetizer_send": ["usbh_kbd_cb_tx"]}
K_FLAGS = ["-fno-lto", "-mno-outline-atomics", "-fno-jump-tables", "-fno-tree-switch-conversion", "-fno-tree-loop-distribute-patterns", "-fno-optimize-sibling-calls"]
K_UNIT_OBJS = ["am_hid_report.c", "am_kbd_state.c", "am_packetizer.c", "am_hid_mount.c"]       # the four unit objects (src/hal/usbhid/)
K_SRC = {"usb_kbd.c": "src/hal/rpi4/usb_kbd.c", "am_hid_report.c": "src/hal/usbhid/am_hid_report.c", "am_kbd_state.c": "src/hal/usbhid/am_kbd_state.c",
         "am_packetizer.c": "src/hal/usbhid/am_packetizer.c", "am_hid_mount.c": "src/hal/usbhid/am_hid_mount.c", "am_keymap.c": "src/hal/usbhid/am_keymap.c"}
K_STACK = 4096
# R0574 (ADR-0090 AMENDMENT A4, RATIFIED 2026-11-26; spec MJ-5.2-5.9): THE K RANGE'S SECOND TENANT, by LIST CHANGES ONLY (2026-11-29, Gate 3). Every rule above keeps its meaning;
# the lists below are ADDED when the build directory carries usb_ptr.c.obj (a usb-ptr=on image): enable_ptr() extends the lists in place, so that the retained R0573 fixture
# (no usb_ptr.o) is read exactly as at R0573's freeze. The K2 literals of the two mouse-converter functions are READ from the candidate's linked ELF at Gate 3 (MJ-5.4).
K_PTR_ENTRIES = ["usbh_ptr_init", "usbh_ptr_mount", "usbh_ptr_unmount", "usbh_ptr_report", "usbh_ptr_dead", "usbh_ptr_arm_ok", "usbh_ptr_hold_poll", "usbh_ptr_tick"]
K_PTR_CBS = ["usbh_ptr_cb_mout"]
K_KBD_HELPERS = ["usbh_kbd_publish", "usbh_kbd_free", "usbh_kbd_stage_guard"]      # MJ-5.2: extern, named usbh_kbd_*, in the K range, NOT entry points
K_PTR_UNIT_OBJS = ["am_mouse_report.c", "am_pad_report.c"]
K_PTR_SRC = {"usb_ptr.c": "src/hal/rpi4/usb_ptr.c", "am_mouse_report.c": "src/hal/usbhid/am_mouse_report.c", "am_pad_report.c": "src/hal/usbhid/am_pad_report.c"}
K_PTR_DEAD_CALLERS = ["usbh_ptr_mount", "usbh_ptr_unmount", "usbh_ptr_report", "usbh_ptr_tick", "usbh_ptr_hold_poll"]    # MJ-5.3: usbh_dead only from these and the three of the keyboard
K_PTR_K2 = {"am_mouse_report_feed": 3, "am_mouse_report_floor": 1}
K_PTR_K8 = {"am_mouse_report_feed": ["usbh_ptr_cb_mout"], "am_mouse_report_floor": ["usbh_ptr_cb_mout"]}
K_KBD_ENTRIES0 = list(K_ENTRIES)
PTR = [False]
# R0576 (ADR-0090 AMENDMENT A5, RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)"; spec usb_other_pads.md OP-14; AMENDED BY NAME at R0576's Gate 3, 2026-12-01): THE WALK JOINS THE
# K RANGE, by LIST CHANGES ONLY. When the build directory carries am_hid_select.c.obj (a usb-pad=on image) enable_pad() extends the lists: the NINTH entry point of usb_ptr.o, the two new K
# objects (the Pi-only selection in src/hal/rpi4/ and the shared walk), their includes; A4.2's refusal of "a function of am_hid_descriptor.o" is therefore LIFTED for this image only (the walk
# is a K object), and stays for am_pad_quirk.o; no K2 literal (neither object holds an indirect call), no K8 target, no callback, no new usbh_dead caller. A PTR-only image (R0574's candidate and
# its fixture FX4) keeps A4.2's lists word for word: K1's meaning is unchanged per image (C-7).
K_PAD_ENTRIES = ["usbh_ptr_pad_walk"]
K_PAD_UNIT_OBJS = ["am_hid_select.c", "am_hid_descriptor.c"]
K_PAD_SRC = {"am_hid_select.c": "src/hal/rpi4/am_hid_select.c", "am_hid_descriptor.c": "src/hal/usbhid/am_hid_descriptor.c"}
K_PAD_INC = {'"am_hid_select.h"', '"am_hid_descriptor.h"', '"../usbhid/am_hid_descriptor.h"', '"../usbhid/am_pad_report.h"'}
PAD = [False]


def enable_ptr():
    if PTR[0]: return
    PTR[0] = True
    K_ENTRIES.extend(K_PTR_ENTRIES); K_CBS.extend(K_PTR_CBS); K_DEAD_CALLERS.extend(K_PTR_DEAD_CALLERS)
    K_UNIT_OBJS.extend(K_PTR_UNIT_OBJS); K_SRC.update(K_PTR_SRC); K2_COUNT.update(K_PTR_K2); K8_TARGETS.update(K_PTR_K8)


def enable_pad():
    if PAD[0]: return
    PAD[0] = True
    K_ENTRIES.extend(K_PAD_ENTRIES); K_PTR_ENTRIES.extend(K_PAD_ENTRIES)
    K_UNIT_OBJS.extend(K_PAD_UNIT_OBJS); K_SRC.update(K_PAD_SRC)


def glue_objs():
    return ["usb_kbd.c"] + (["usb_ptr.c"] if PTR[0] else [])


def base_name(n):
    return CLONE.sub("", n)


def operands(ops):
    out, depth, cur = [], 0, ""
    for ch in ops:
        if ch in "[{": depth += 1
        if ch in "]}": depth -= 1
        if ch == "," and depth == 0: out.append(cur.strip()); cur = ""
        else: cur += ch
    if cur.strip(): out.append(cur.strip())
    return out


def xreg(r):
    m = re.match(r"^[xw](\d+)$", r.strip())
    return int(m.group(1)) if m else None


def num(t):
    t = t.strip().lstrip("#")
    return int(t, 0)


def resolve(ins, i, reg, page, rec=None):
    """The addresses an adrp at ins[i] yields, as the code uses them: page + the lo12 of the add or the load/store offset that consumes it, read along the function in address
    order (a register is followed through add/mov copies and dropped when redefined or clobbered by a call). A pointer that is only passed on (never loaded through) is one
    address, its own value. Returns the sorted set of final addresses."""
    nodes = []
    tr = {reg: 0}
    nodes.append({"val": page, "mem": [], "kids": 0})
    def child(parent, val):
        nodes[parent]["kids"] += 1
        nodes.append({"val": val, "mem": [], "kids": 0}); return len(nodes) - 1
    # R0574 (2026-11-29, Gate 3; a dated note): an UNCONDITIONAL branch BACK to an instruction before this adrp that this scan has not read (the compiler's out-of-line "cold" block:
    # `adrp x5, <page>; b <the hot code>`, the consumers of x5 being in the hot code) is followed, once: without it the register had no consumer in the linear tail and the page's own
    # value (+0x0) was read as the address (U10 on usbh_worker_step in the usb-ptr image). A branch back into code already read, or forward, is read linearly as before.
    addr_ix = {a: n for n, (a, _, _) in enumerate(ins)}
    seen_ix = set()
    k = i + 1
    while k < len(ins):
        ia, op, ops = ins[k]
        seen_ix.add(k)
        k += 1
        if not tr: break
        if op == "b":
            tg = re.match(r"^([0-9a-f]+) <", ops.strip())
            tix = addr_ix.get(int(tg.group(1), 16)) if tg else None
            if tix is not None and tix <= i and tix not in seen_ix:
                k = tix; continue
        if op in ("bl", "blr"):
            for r in range(0, 19): tr.pop(r, None)
            tr.pop(30, None); continue
        o = operands(ops)
        d = xreg(o[0]) if o else None
        mem = None
        for t in o:
            m = re.match(r"^\[(x\d+|sp)(?:,\s*(.*))?\](!?)$", t)
            if m: mem = m; break
        if mem and mem.group(1).startswith("x"):
            b = int(mem.group(1)[1:])
            if b in tr:
                off, rest = 0, (mem.group(2) or "")
                mo = re.match(r"^#(-?(?:0x[0-9a-f]+|\d+))$", rest.strip())
                if mo: off = int(mo.group(1), 0)
                n = nodes[tr[b]]; n["mem"].append(n["val"] + off)
                if rec is not None: rec.setdefault(ia, []).append(n["val"] + off)   # the effective address of the instruction at ia (the callers' per-instruction reading)
            if op.startswith("ld"):
                for r in (xreg(o[0]), xreg(o[1]) if op in ("ldp", "ldpsw") and len(o) > 1 else None):
                    if r is not None: tr.pop(r, None)
            continue
        if op in ("add", "sub") and len(o) >= 3 and d is not None:
            s1 = xreg(o[1])
            if s1 in tr and o[1].startswith("x"):
                mo = re.match(r"^#(0x[0-9a-f]+|\d+)$", o[2])
                if mo:
                    v = int(mo.group(1), 0)
                    if len(o) > 3 and o[3].startswith("lsl"): v <<= int(re.search(r"#(\d+)", o[3]).group(1))
                    val = nodes[tr[s1]]["val"] + (v if op == "add" else -v)
                else: val = nodes[tr[s1]]["val"]       # a register index: the base is the address (the index is unknown, a non-negative offset into the object)
                tr[d] = child(tr[s1], val); continue
            s2 = xreg(o[2]) if o[2][0] in "xw" else None
            if s2 in tr and o[2].startswith("x") and op == "add":
                tr[d] = child(tr[s2], nodes[tr[s2]]["val"]); continue
        if op == "mov" and len(o) == 2 and d is not None and o[1].startswith("x") and xreg(o[1]) in tr:
            tr[d] = child(tr[xreg(o[1])], nodes[tr[xreg(o[1])]]["val"]); continue
        if d is not None and op not in ("cmp", "cmn", "tst", "b", "cbz", "cbnz", "tbz", "tbnz", "ret", "nop", "br") and not op.startswith(("st", "b.")):
            tr.pop(d, None)
    out = set()
    for n in nodes:
        if n["mem"]: out.update(n["mem"])
        elif n["kids"] == 0: out.add(n["val"])
    return sorted(out)


def k_adrps(F, f):
    r = []
    ins = F[f]["ins"]
    for i, (a, op, ops) in enumerate(ins):
        if op != "adrp": continue
        m = re.match(r"(x\d+), ([0-9a-f]+)", ops)
        if m: r.append((a, int(m.group(2), 16), resolve(ins, i, int(m.group(1)[1:]), int(m.group(2), 16))))
    return r


def is_indirect(op, ops):
    return op == "blr" or (op == "br" and ops.strip() != "x30")


def k_closure(F, K, roots, follow_table=True):
    """The functions reached from roots over direct branches into the allowed sets (usb_kbd.o, the four unit objects, am_keymap_modifier) and, for a function that holds an
    indirect transfer, K8's table edges. The closed six are returned apart (not followed: they are the worker's). Returns (set, outside) with outside = [(f, target)]."""
    allowed = K["allowed"]
    seen, todo, outside, six = set(), list(roots), [], set()
    while todo:
        f = todo.pop()
        if f in seen or f not in F: continue
        seen.add(f)
        for _, op, ops in F[f]["ins"]:
            if BRANCH.match(op):
                t, _ = target(ops)
                if not t or t == f: continue
                b = base_name(t)
                if b in K_SIX: six.add(b)
                elif b in allowed: todo.append(t)
                else: outside.append((f, t))
            elif follow_table and is_indirect(op, ops) and base_name(f) in K8_TARGETS:
                todo.extend(K8_TARGETS[base_name(f)])
    return seen, outside, six


def frame_of(F, f):
    s = 0
    for _, op, ops in F[f]["ins"]:
        m = re.match(r"sp, sp, #(0x[0-9a-f]+|\d+)$", ops)
        if op == "sub" and m: s += int(m.group(1), 0)
        m = re.search(r"\[sp, #-(0x[0-9a-f]+|\d+)\]!$", ops)
        if op in ("stp", "str") and m: s += int(m.group(1), 0)
    return s


def k_rules(I, rng):
    F, nm, K, src = I["F"], I["nm"], I["K"], I["src"]
    R = {k: [] for k in KROWS}
    sym = {n: (a, s) for n, a, s in nm}
    nmt = I["nmtype"]
    allowed = K["allowed"]
    # the entry points
    for e in K_ENTRIES:
        if e not in F: R["K1"].append("entry point %s is not in the listing" % e)
    ext = set(K["kext_kbd"])
    want_kext = set(K_KBD_ENTRIES0) | (set(K_KBD_HELPERS) if PTR[0] else set())     # MJ-5.2: with usb_ptr.o, three more extern usbh_kbd_* functions (the shared publisher and its two helpers)
    if ext != want_kext: R["K1"].append("the extern functions of usb_kbd.o are %s, not the eight entry points%s" % (sorted(ext ^ want_kext), " and the three helpers" if PTR[0] else ""))
    if PTR[0] and set(K["kext_ptr"]) != set(K_PTR_ENTRIES): R["K1"].append("the extern functions of usb_ptr.o are %s, not the eight entry points" % sorted(set(K["kext_ptr"]) ^ set(K_PTR_ENTRIES)))
    kr, outside, six = k_closure(F, K, [e for e in K_ENTRIES if e in F])
    I["nk"] = len(kr)
    KI = [(f, a, op, ops) for f in sorted(kr) for a, op, ops in F[f]["ins"]]
    # K1
    for f, t in outside: R["K1"].append("%s branches to %s" % (f, t))
    for f, _, op, ops in KI:
        if re.search(r"<(memset|memcpy|memmove|__aarch64_[a-z0-9_]*)>", ops): R["K1"].append("%s names %s" % (f, ops))
    callers = sorted({f for f, _, op, ops in KI if BRANCH.match(op) and target(ops)[0] and base_name(target(ops)[0]) == "usbh_dead"})
    for f in callers:
        if base_name(f) not in K_DEAD_CALLERS: R["K1"].append("usbh_dead is called from %s (only %s may call it)" % (f, "/".join(K_DEAD_CALLERS)))
    dcl, _, dsix = k_closure(F, K, ["usbh_kbd_dead"] if "usbh_kbd_dead" in F else [])
    if "usbh_dead" in dsix: R["K1"].append("usbh_dead is reached from usbh_kbd_dead's closure")
    if PTR[0]:
        _, _, psix = k_closure(F, K, ["usbh_ptr_dead"] if "usbh_ptr_dead" in F else [])
        if "usbh_dead" in psix: R["K1"].append("usbh_dead is reached from usbh_ptr_dead's closure")
    for c in K_CBS:
        if c in F and "usbh_dead" in k_closure(F, K, [c])[2]: R["K1"].append("usbh_dead is reached from the callback %s" % c)
    # K2
    for f in sorted(kr):
        n = sum(1 for _, op, ops in F[f]["ins"] if is_indirect(op, ops))
        want = K2_COUNT.get(base_name(f), 0)
        if n != want: R["K2"].append("%s holds %d indirect transfer(s), the literal is %d" % (f, n, want))
    for f in sorted(K2_COUNT):
        if f not in kr and f in F: R["K2"].append("%s is not in the K range (the literal table names it)" % f)
    # K7 / K3: the addresses formed
    kmod = sym.get(K_EXC_OBJ)
    nkmod = sum(1 for n, a, s in nm if n == K_EXC_OBJ)
    def text_sym(addr):
        for n, a, s in K["tsyms"]:
            if a <= addr < a + max(s, 1): return n, a
        return None
    def in_obj(addr, name):
        return name in sym and sym[name][0] <= addr <= sym[name][0] + sym[name][1]
    cbaddr = {sym[c][0]: c for c in K_CBS if c in sym}
    formed = collections.defaultdict(set)
    exc_adrp = 0
    for f in sorted(kr):
        for a, page, addrs in k_adrps(F, f):
            for ad in addrs:
                ts = text_sym(ad)
                if ts:
                    formed[f].add(ad)
                    continue
                if in_obj(ad, "usbh_state") or in_obj(ad, "usbh_dma"): continue
                if kmod and kmod[0] <= ad <= kmod[0] + K_EXC_SIZE:
                    if base_name(f) != K_EXC_FN: R["K7"].append("%s forms an address in k_modifiers (0x%x): only %s may" % (f, ad, K_EXC_FN))
                    else: exc_adrp += 1
                    continue
                R["K7"].append("%s: adrp 0x%x resolves to 0x%x, outside usbh_state, usbh_dma and the exception" % (f, page, ad))
    exc_adrps = [x for x in k_adrps(F, K_EXC_FN)] if K_EXC_FN in F else []
    if len(exc_adrps) != 1: R["K7"].append("%s holds %d adrp(s); the exception is exactly one" % (K_EXC_FN, len(exc_adrps)))
    elif not any(kmod and kmod[0] <= ad <= kmod[0] + K_EXC_SIZE for ad in exc_adrps[0][2]): R["K7"].append("%s's adrp resolves to %s, not into k_modifiers" % (K_EXC_FN, ["0x%x" % x for x in exc_adrps[0][2]]))
    if nkmod != 1: R["K7"].append("the symbol %s is defined %d times in the ELF" % (K_EXC_OBJ, nkmod))
    # K3 (R0574: the same rule, the sentence EXACTLY FIVE: the four usbh_kbd_cb_* statics formed in usbh_kbd_init and usbh_ptr_cb_mout formed in usbh_ptr_init, nowhere else)
    FORM = {"usbh_kbd_init": [c for c in K_CBS if c.startswith("usbh_kbd_cb_")]}
    if PTR[0]: FORM["usbh_ptr_init"] = list(K_PTR_CBS)
    FORMAD = {f: {sym[c][0] for c in cs if c in sym} for f, cs in FORM.items()}
    for f, adset in sorted(formed.items()):
        for ad in sorted(adset):
            if f not in FORM: R["K3"].append("%s forms the .text address 0x%x (%s)" % (f, ad, text_sym(ad)[0]))
            elif ad not in FORMAD[f]: R["K3"].append("%s forms the .text address 0x%x (%s), not one of its callbacks" % (f, ad, text_sym(ad)[0]))
    for f, cs in FORM.items():
        got = formed.get(f, set())
        for c in cs:
            if c in sym and sym[c][0] not in got: R["K3"].append("%s does not form %s" % (f, c))
    if len(cbaddr) != len(K_CBS): R["K3"].append("the %d callbacks are not all in the symbol table" % len(K_CBS))
    # K4
    for u in glue_objs() + K_UNIT_OBJS:
        for sec, size in K["objs"][u]["sec"]:
            if sec.startswith((".rodata", ".data", ".bss")) and size != 0: R["K4"].append("%s.obj: %s of size 0x%x" % (u, sec, size))
    OK_INC = {"<stdint.h>", "<stddef.h>", "<stdbool.h>", "<stdatomic.h>", '"usb_host.h"', '"usb_host_hw.h"', '"usb_cells.h"', '"aminds/am_packet.h"', '"am_packet.h"',
              '"../usbhid/am_hid_report.h"', '"../usbhid/am_hid_mount.h"', '"../usbhid/am_kbd_state.h"', '"../usbhid/am_packetizer.h"',
              '"am_hid_report.h"', '"am_hid_mount.h"', '"am_kbd_state.h"', '"am_packetizer.h"', '"am_keymap.h"',
              '"am_mouse_report.h"', '"am_pad_report.h"', '"../usbhid/am_mouse_report.h"', '"../usbhid/am_pad_report.h"'}      # R0574: the two units' own headers
    if PAD[0]: OK_INC |= K_PAD_INC                                                                  # R0576 (A5.3 K4): the selection's and the walk's own headers
    FORBID = re.compile(r"\b(uart0_|am_fb_|am_audio_|am_storage_|am_sd_|mmu_|am_pmu_|am_machine|pcie_rpi4|usb0_|smp_rpi4|aminds/|mbox|g_mbox)")
    for u in glue_objs() + K_UNIT_OBJS:
        t = strip_c(src[u])
        for m in re.finditer(r"^\s*#\s*include\s+(\S+)", t, re.M):
            if m.group(1) not in OK_INC: R["K4"].append("%s includes %s" % (u, m.group(1)))
        body = re.sub(r'"(\\.|[^"\\\n])*"', '""', re.sub(r"^\s*#\s*include[^\n]*", "", t, flags=re.M))
        if FORBID.search(body): R["K4"].append("%s names %s" % (u, FORBID.search(body).group(1)))
    # K5
    for u in glue_objs() + K_UNIT_OBJS:
        toks = K["cmds"].get(u, "").split()
        if not toks: R["K5"].append("%s: no compile command found in the build" % u); continue
        for fl in K_FLAGS:
            if fl not in toks: R["K5"].append("%s lacks %s" % (u, fl))
        if "-fno-lto" in toks and "-flto" in toks and toks.index("-fno-lto") < max(i for i, x in enumerate(toks) if x == "-flto"): R["K5"].append("%s: -flto after -fno-lto" % u)
    toks = K["cmds"].get("am_keymap.c", "").split()
    if "-fno-lto" not in toks: R["K5"].append("am_keymap.c lacks -fno-lto")
    # K6: U5, U7, U8, U9, U11 over the K range
    X8 = re.compile(r"^(ld[a]?xr[bh]?|st[l]?xr[bh]?|ld[a]?xp|st[l]?xp|cas[a-z]*|ldadd[a-z]*|swp[a-z]*|ldclr[a-z]*|ldset[a-z]*|ldeor[a-z]*)$")
    WIN = (0xFC000000, 0x100000000)
    for f, _, op, ops in KI:
        if op == "mrs" and not re.search(r",\s*(cntpct_el0|cntfrq_el0)$", ops): R["K6"].append("%s: mrs %s" % (f, ops))
        if op == "msr": R["K6"].append("%s: msr %s" % (f, ops))
        if op in ("dc", "ic", "tlbi", "at"): R["K6"].append("%s: %s (cache maintenance is the two helpers' alone)" % (f, op))
        if X8.match(op): R["K6"].append("%s: %s" % (f, op))
        if re.search(r"<uart0_", ops): R["K6"].append("%s names uart0_" % f)
        if re.search(r"<(__bss_\w+|mmu_enable|build_tables)", ops): R["K6"].append("%s references %s" % (f, ops))
        if op == "adrp":
            m = re.match(r"(x\d+), ([0-9a-f]+)", ops)
            if m and WIN[0] <= int(m.group(2), 16) < WIN[1]: R["K6"].append("%s: adrp of page 0x%s (a peripheral)" % (f, m.group(2)))
    lits = {}
    for f, a_, op, ops in KI:
        m = re.match(r"(x\d+|w\d+), #(0x[0-9a-f]+|\d+)(, lsl #(\d+))?$", ops)
        raw = F.get(f, {}).get("raw", {}).get(a_)
        if (op == "movz" or (op == "mov" and raw is not None and (raw & 0x7F800000) == 0x52800000)) and m:
            lits[(f, m.group(1)[1:])] = int(m.group(2), 0) << int(m.group(4) or 0)
        elif op == "movk" and m and (f, m.group(1)[1:]) in lits:
            lits[(f, m.group(1)[1:])] |= int(m.group(2), 0) << int(m.group(4) or 0)
        else: continue
        if WIN[0] <= lits[(f, m.group(1)[1:])] < WIN[1]: R["K6"].append("%s: a literal 0x%x (a peripheral)" % (f, lits[(f, m.group(1)[1:])]))
    for u in glue_objs() + K_UNIT_OBJS:
        if re.search(r"\buart0_", strip_c(src[u])): R["K6"].append("%s names uart0_" % u)
    # K8: the call graph of the union
    wk = set(rng) | kr | {x for x in six} | set(K_SIX)
    def succ(f):
        out = []
        for _, op, ops in F[f]["ins"]:
            if BRANCH.match(op):
                t, _ = target(ops)
                if t and t != f and t in F and (t in wk or t in kr): out.append(t)
            elif is_indirect(op, ops):
                out.extend(c for c in K8_TARGETS.get(base_name(f), []) if c in F)
        return out
    # the bound is the heaviest path that ENTERS the K range (the worker-only paths are U12's, over the worker's range, unchanged); the graph is acyclic as a whole
    memo, onstack, cyc = {}, [], []
    def depth(f):          # (frames of the heaviest path from f, whether it passed through the K range)
        if f in memo: return memo[f]
        if f in onstack:
            cyc.append(" -> ".join(onstack[onstack.index(f):] + [f])); return (0, False)
        onstack.append(f)
        best = None
        for t in succ(f):
            v, ink = depth(t)
            if (ink or t in kr) and (best is None or v > best): best = v
        onstack.pop()
        memo[f] = (frame_of(F, f) + (best or 0), best is not None or f in kr)
        return memo[f]
    d = depth("usbh_worker_step")[0] if "usbh_worker_step" in F else 0
    I["k8"] = d
    if cyc: R["K8"].append("a cycle in the call graph: %s" % cyc[0])
    elif d > K_STACK: R["K8"].append("the heaviest chain of frames from usbh_worker_step sums to %d bytes (> %d)" % (d, K_STACK))
    # THE EXCEPTION
    if K_EXC_FN not in F or K_EXC_FN not in K["udefs_keymap"]: R["X1"].append("%s is not a function of am_keymap.o in the listing" % K_EXC_FN)
    else:
        for _, op, ops in F[K_EXC_FN]["ins"]:
            if BRANCH.match(op):
                t, _ = target(ops)
                if t and t != K_EXC_FN: R["X1"].append("%s: %s %s leaves the function (it is a leaf)" % (K_EXC_FN, op, ops))
            if is_indirect(op, ops): R["X1"].append("%s: %s %s (it is a leaf)" % (K_EXC_FN, op, ops))
        XS = re.compile(r"^(st.*|ldadd[a-z]*|ldclr[a-z]*|ldeor[a-z]*|ldset[a-z]*|ldsmax[a-z]*|ldsmin[a-z]*|ldumax[a-z]*|ldumin[a-z]*|cas[a-z]*|swp[a-z]*)$")
        for _, op, ops in F[K_EXC_FN]["ins"]:
            if XS.match(op): R["X3"].append("%s: %s %s" % (K_EXC_FN, op, ops))
    if kmod is None or kmod[1] != K_EXC_SIZE or nmt.get(K_EXC_OBJ, "r") not in ("r", "R"): R["X2"].append("%s is %s (nm -S size %s, type %s): it must be one 8-byte read-only object" % (K_EXC_OBJ, "absent" if kmod is None else "present", None if kmod is None else kmod[1], nmt.get(K_EXC_OBJ)))
    return R


def rules(I):
    F, nm, objs, src, base_entry = I["F"], I["nm"], I["objs"], I["src"], I["base_entry"]
    R = {k: [] for k in ["U%d" % i for i in range(1, 13)]}
    if I.get("K"): R.update({k: [] for k in KROWS})
    kext = I.get("kext", frozenset())
    rng = reach(F, "usbh_worker_step", kext) if "usbh_worker_step" in F else set()
    if not rng: R["U3"].append("usbh_worker_step is not in the listing")
    asm = [f for f in F if f == "smp_usb_worker" or f.startswith("uw_")]
    asm.sort(key=lambda f: F[f]["addr"])
    A = [(f, a, op, ops) for f in asm for a, op, ops in F[f]["ins"]]
    RI = [(f, a, op, ops) for f in sorted(rng) for a, op, ops in F[f]["ins"]]
    # U1
    pp = I["entry_pp"]
    k = pp.index("smp_idle:") if "smp_idle:" in pp else -1
    seq = [l.strip() for l in pp[k + 1:].split("\n") if l.strip() and not l.strip().endswith(":")][:11] if k >= 0 else []
    seq = [re.sub(r"\s+", " ", re.sub(r"\s*,\s*", ", ", x)) for x in seq]
    want = ["cmp x21, #1", "b.eq smp_den_worker", "cmp x21, #2", "b.eq smp_flip_worker", "cmp x21, #3", "b.eq smp_usb_worker"]
    if seq[:6] != want: R["U1"].append("smp_idle begins %s" % seq[:6])
    loop = seq[6:11]
    if len(loop) < 5 or loop[0] != "wfe" or not loop[1].startswith("ldr ") or not loop[2].startswith("add ") or not loop[3].startswith("str ") or loop[4] != "b smp_idle":
        R["U1"].append("the idle loop after the branches is %s" % loop)
    if I["entry_off"] != base_entry: R["U1"].append("smp_entry.S without its AM_CORES_USB block is not the pre-R0568 text")
    n = sum(1 for _, op, ops in F.get("smp_idle", {"ins": []})["ins"] if BRANCH.match(op) and target(ops)[0] == "smp_usb_worker")
    if n != 1: R["U1"].append("smp_idle branches to smp_usb_worker %d time(s) in the ELF" % n)
    # U2
    lab = set(asm)
    bls = [(f, ops) for f, _, op, ops in A if op == "bl"]
    if [target(o)[0] for _, o in bls] != ["usbh_worker_step"]: R["U2"].append("the assembly's bl's are %s" % [target(o)[0] for _, o in bls])
    for f, _, op, ops in A:
        if BRANCH.match(op) and op != "bl":
            t, _ = target(ops)
            if t not in lab: R["U2"].append("%s: %s %s leaves the file" % (f, op, ops)); break
    def norm(f, op, ops):
        t, _ = target(ops)
        return (f, op, t) if BRANCH.match(op) else (f, op)
    SK = []
    in_blk = False
    for f, _, op, ops in A:
        if f == "uw_loop": in_blk = False
        if in_blk: continue
        SK.append(norm(f, op, ops))
        if f == "uw_go" and op == "b.ne": in_blk = True
    want2 = [("uw_paint", "cmp"), ("uw_paint", "b.hs", "uw_ctx"), ("uw_paint", "str"), ("uw_paint", "b", "uw_paint"),
             ("uw_ctx", "adrp"), ("uw_ctx", "add"),
             ("uw_wait", "ldr"), ("uw_wait", "cbz", "uw_pause"), ("uw_wait", "ldar"), ("uw_wait", "cbnz", "uw_go"),
             ("uw_pause", "yield"), ("uw_pause", "b", "uw_wait"), ("uw_go", "cmp"), ("uw_go", "b.ne", "uw_idle"),
             ("uw_loop", "mov"), ("uw_loop", "bl", "usbh_worker_step"), ("uw_loop", "cbnz", "uw_idle"), ("uw_loop", "wfe"), ("uw_loop", "b", "uw_loop"),
             ("uw_idle", "wfe"), ("uw_idle", "b", "uw_idle")]
    head = [x for x in SK if x[0] == "smp_usb_worker"]
    rest = [x for x in SK if x[0] != "smp_usb_worker"]
    if [x[1] for x in head][:3] != ["adrp", "add", "add"] or len(head) < 6: R["U2"].append("the paint's set-up is %s" % [x[1] for x in head])
    if rest != want2:
        d = next((i for i, (x, y) in enumerate(zip(rest, want2)) if x != y), min(len(rest), len(want2)))
        R["U2"].append("the skeleton differs at %d: %s, want %s" % (d, rest[d] if d < len(rest) else None, want2[d] if d < len(want2) else None))
    # U3
    defined = set()
    for u in UNITS: defined |= objs[u]["def"]
    for f, _, op, ops in RI:
        if BRANCH.match(op):
            t, _ = target(ops)
            if t and t != f and t not in kext and (not t.startswith("usbh_") or t not in defined): R["U3"].append("%s branches to %s" % (f, t))
        if re.search(r"<(memset|memcpy|memmove|__aarch64_[a-z0-9_]*)>", ops): R["U3"].append("%s names %s" % (f, ops))
    # U4
    OK_INC = {"<stdint.h>", "<stddef.h>", "<stdbool.h>", "<stdatomic.h>", '"usb_host.h"', '"usb_host_hw.h"', '"usb_cells.h"'}
    FORBID = re.compile(r"\b(uart0_|am_fb_|am_audio_|am_storage_|am_sd_|mmu_|am_pmu_|am_machine|pcie_rpi4|usb0_|smp_rpi4|aminds/|mbox|g_mbox)")
    for u in UNITS:
        raw = src[u]; t = strip_c(raw)
        for m in re.finditer(r"^\s*#\s*include\s+(\S+)", t, re.M):
            if m.group(1) not in OK_INC: R["U4"].append("%s includes %s" % (u, m.group(1)))
        if FORBID.search(re.sub(r'"(\\.|[^"\\\n])*"', '""', re.sub(r"^\s*#\s*include[^\n]*", "", t, flags=re.M))): R["U4"].append("%s names %s" % (u, FORBID.search(t).group(1)))
        # a string literal outside _Static_assert's message and the seam's __asm__ templates (neither is an object: no .rodata)
        t_s = re.sub(r"_Static_assert\s*\((?:[^()]|\([^()]*\))*\)", "", re.sub(r"__asm__\s+volatile\s*\((?:[^()]|\([^()]*\))*\)", "", t))
        if re.search(r'"(\\.|[^"\\\n])*"', re.sub(r"^\s*#[^\n]*", "", t_s, flags=re.M)): R["U4"].append("%s holds a string literal" % u)
        if re.search(r"\bstatic\s+(volatile\s+)?const\b|\bconst\s+[A-Za-z_][\w\s\*]*\s+[A-Za-z_]\w*\s*(\[[^\]]*\])*\s*=[^=]", re.sub(r"\([^()]*\)", "()", t)) and \
           re.search(r"^(static\s+)?(volatile\s+)?const\b", t, re.M):
            R["U4"].append("%s defines a const object of static storage" % u)
        for m in re.finditer(r"\b(?:uint8_t|uint16_t|uint32_t|uint64_t|int|unsigned|struct\s+\w+|\w+_t)\s+\w+\s*\[([^\]]*)\]\s*=\s*\{([^}]*)\}", t):
            body = m.group(2).strip()
            if body and re.sub(r"[\s0u,]", "", body) != "": R["U4"].append("%s: an aggregate with a non-zero constant initialiser" % u)
        for m in re.finditer(r"\(\s*struct\s+\w+\s*\)\s*\{|=\s*\{\s*0?\s*\}", t):
            R["U4"].append("%s: a zero-initialised or compound-literal aggregate (%s)" % (u, m.group(0).strip()))
        for sec, size in objs[u]["sec"]:
            if sec.startswith(".rodata") and size != 0: R["U4"].append("%s.obj: %s of size 0x%x" % (u, sec, size))
    # U5
    for f, _, op, ops in RI:
        if op == "mrs" and not re.search(r",\s*(cntpct_el0|cntfrq_el0)$", ops): R["U5"].append("%s: mrs %s" % (f, ops))
        if op == "msr": R["U5"].append("%s: msr %s" % (f, ops))
    blk, on = [], False
    for f, _, op, ops in A:
        if f == "uw_loop": on = False
        if on: blk.append(re.sub(r"\s+", " ", "%s %s" % (op, ops)).strip())
        if f == "uw_go" and op == "b.ne": on = True
    W5 = [r"mrs (x\d+), cntkctl_el1", r"and (x\d+), \1, #0xffffffffffffff03", r"and (x\d+), \1, #0xfffffffffffdffff", r"mov (x\d+), #0xb4",
          r"orr (x\d+), \1, (x\d+)", r"msr cntkctl_el1, (x\d+)", r"isb"]
    ok5 = len(blk) == 7
    if ok5:
        r0 = re.match(W5[0], blk[0]); ok5 = bool(r0)
        if ok5:
            x = r0.group(1)
            m4 = re.match(r"mov (x\d+), #0xb4$", blk[3])
            exp = ["mrs %s, cntkctl_el1" % x, "and %s, %s, #0xffffffffffffff03" % (x, x), "and %s, %s, #0xfffffffffffdffff" % (x, x),
                   None, None, "msr cntkctl_el1, %s" % x, "isb"]
            ok5 = m4 is not None and all(e is None or e == b for e, b in zip(exp, blk)) and blk[4] == "orr %s, %s, %s" % (x, x, m4.group(1))
    if not ok5: R["U5"].append("uw_go's block is %s" % blk)
    for f, _, op, ops in A:
        if op in ("mrs", "msr") and "cntkctl_el1" not in ops: R["U5"].append("the assembly: %s %s" % (op, ops))
    if sum(1 for f, _, op, ops in A if op == "msr") != 1: R["U5"].append("the assembly holds %d msr" % sum(1 for f, _, op, ops in A if op == "msr"))
    # U6
    for f, _, op, ops in RI + A:
        if op in ("svc", "hvc", "smc", "sev", "sevl", "wfi"): R["U6"].append("%s: %s" % (f, op))
    for f, _, op, ops in RI:
        if op == "wfe": R["U6"].append("%s: wfe in the range" % f)
        if op in ("br", "blr"): R["U6"].append("%s: %s %s" % (f, op, ops))
    for f, _, op, ops in A:
        if op == "wfe" and f not in ("uw_loop", "uw_idle"): R["U6"].append("%s: wfe" % f)
    # U7
    for f, _, op, ops in RI:
        if op == "dc" and (not re.match(r"(cvac|civac),", ops) or CLONE.sub("", f) not in ("usbh_hw_clean", "usbh_hw_civac")): R["U7"].append("%s: dc %s" % (f, ops))
        if op in ("ic", "tlbi", "at"): R["U7"].append("%s: %s" % (f, op))
    # U8
    X8 = re.compile(r"^(ld[a]?xr[bh]?|st[l]?xr[bh]?|ld[a]?xp|st[l]?xp|cas[a-z]*|ldadd[a-z]*|swp[a-z]*|ldclr[a-z]*|ldset[a-z]*|ldeor[a-z]*)$")
    for f, _, op, ops in RI + A:
        if X8.match(op): R["U8"].append("%s: %s" % (f, op))
    # U9, U10
    sym = {n: (a, s) for n, a, s in nm}
    def inside(addr, name):
        if name not in sym: return False
        a, s = sym[name]; return a <= addr <= a + s
    WIN = (0xFC000000, 0x100000000)
    for f, _, op, ops in RI + A:
        if op == "adrp":
            m = re.match(r"(x\d+), ([0-9a-f]+)", ops)
            if m and WIN[0] <= int(m.group(2), 16) < WIN[1]: R["U9"].append("%s: adrp of page 0x%s" % (f, m.group(2)))
    lits = {}
    def is_movz(f, a, op):   # "mov" is objdump's alias of movz, movn and orr: the encoding decides (sf|op=10|100101: 0x52800000)
        if op == "movz": return True
        raw = F.get(f, {}).get("raw", {}).get(a)
        return op == "mov" and raw is not None and (raw & 0x7F800000) == 0x52800000
    for f, a_, op, ops in RI + A:
        m = re.match(r"(x\d+|w\d+), #(0x[0-9a-f]+|\d+)(, lsl #(\d+))?$", ops)
        if is_movz(f, a_, op) and m:
            lits[(f, m.group(1)[1:])] = int(m.group(2), 0) << int(m.group(4) or 0)
        elif op == "movk" and m and (f, m.group(1)[1:]) in lits:
            lits[(f, m.group(1)[1:])] |= int(m.group(2), 0) << int(m.group(4) or 0)
        else: continue
        v = lits[(f, m.group(1)[1:])]
        if WIN[0] <= v < WIN[1]: R["U9"].append("%s: a literal 0x%x" % (f, v))
    for f in sorted(rng):
        ins = F[f]["ins"]
        for i, (_, op, ops) in enumerate(ins):
            if op != "adrp": continue
            m = re.match(r"(x\d+), ([0-9a-f]+)", ops)
            if not m: continue
            reg, page = m.group(1), int(m.group(2), 16)
            if WIN[0] <= page < WIN[1]: continue
            lo = None
            win = list(ins[i + 1:i + 8])
            for n_, (_, opb, opsb) in enumerate(win):      # R0574 (2026-11-29, Gate 3; dated note, see resolve()): an unconditional branch BACK to code before this adrp (an out-of-line cold block) continues the window there
                if opb == "b":
                    tg = re.match(r"^([0-9a-f]+) <", opsb.strip())
                    tix = next((q for q, x in enumerate(ins) if tg and x[0] == int(tg.group(1), 16)), None)
                    if tix is not None and tix <= i: win = win[:n_ + 1] + list(ins[tix:tix + 7])
                    break
            for _, op2, ops2 in win:
                m2 = re.match(r"(x\d+), %s, #(0x[0-9a-f]+|\d+)" % reg, ops2)
                if op2 == "add" and m2: lo = int(m2.group(2), 0); break
                m3 = re.search(r"\[%s(, #(-?0x[0-9a-f]+|-?\d+))?\]" % reg, ops2)
                if m3: lo = int(m3.group(2), 0) if m3.group(2) else 0; break
            addr = page + (lo or 0)
            if not (inside(addr, "usbh_dma") or inside(addr, "usbh_state")):
                R["U10"].append("%s: adrp 0x%x (+0x%x) outside usbh_dma and usbh_state" % (f, page, lo or 0))
    if "usbh_dma" not in sym or sym["usbh_dma"][0] % 65536: R["U10"].append("usbh_dma is not 64 KiB-aligned (%s)" % (sym.get("usbh_dma"),))
    if "usbh_state" not in sym or sym["usbh_state"][0] % 128: R["U10"].append("usbh_state is not 128-aligned (%s)" % (sym.get("usbh_state"),))
    # U11
    for f, _, op, ops in RI:
        if re.search(r"<uart0_", ops) or f.startswith("uart0_"): R["U11"].append("%s names uart0_" % f)
        if op == "msr" and ops.startswith("daif"): R["U11"].append("%s writes daif" % f)
        if re.search(r"<(__bss_\w+|mmu_enable|build_tables)", ops): R["U11"].append("%s references %s" % (f, ops))
    for u in UNITS:
        if re.search(r"\buart0_", strip_c(src[u])): R["U11"].append("%s names uart0_" % u)
    # U12
    def frame(f):
        s = 0
        for _, op, ops in F[f]["ins"]:
            m = re.match(r"sp, sp, #(0x[0-9a-f]+|\d+)$", ops)
            if op == "sub" and m: s += int(m.group(1), 0)
            m = re.search(r"\[sp, #-(0x[0-9a-f]+|\d+)\]!$", ops)
            if op in ("stp", "str") and m: s += int(m.group(1), 0)
        return s
    memo, onstack = {}, set()
    def depth(f):
        if f in memo: return memo[f]
        if f in onstack: raise RecursionError(f)
        onstack.add(f)
        best = 0
        for _, op, ops in F[f]["ins"]:
            if op in ("bl", "b"):
                t, _ = target(ops)
                if t and t != f and t in F and t in rng: best = max(best, depth(t))
        onstack.discard(f)
        memo[f] = frame(f) + best
        return memo[f]
    try:
        d = depth("usbh_worker_step") if "usbh_worker_step" in F else 0
        if d > 4096: R["U12"].append("the deepest chain's frames sum to %d bytes" % d)
        I["u12"] = d
    except RecursionError as e:
        R["U12"].append("recursion through %s" % e)
    I["nrange"] = len(rng)
    if I.get("K"):
        R.update(k_rules(I, rng))
    return R


TITLE = {"U1": "smp_idle's core-3 branch after core 2's; the file without it is pre-R0568's; one branch to smp_usb_worker in the ELF",
         "U2": "the assembly's skeleton (5.2); one bl, to usbh_worker_step; every branch target a label of the file",
         "U3": "the range's call graph closed over usbh_ functions of the four objects; no memset, memcpy, __aarch64_*",
         "U4": "the four units' includes and names; no const table, string, initialised aggregate; .rodata* of size 0 in the four objects",
         "U5": "the range reads only cntpct_el0/cntfrq_el0, writes no system register; uw_go's block is the seven instructions of 5.2",
         "U6": "no svc/hvc/smc/sev/sevl/wfi; wfe only at uw_loop and uw_idle; no br/blr in the range",
         "U7": "dc only cvac/civac, only in usbh_hw_clean/usbh_hw_civac; no ic, tlbi, at",
         "U8": "no exclusive or LSE instruction in the range or the assembly",
         "U9": "no adrp page or movz/movk literal in [0xFC000000, 0x100000000)",
         "U10": "every adrp of the range inside usbh_dma or usbh_state; usbh_dma 64 KiB-, usbh_state 128-aligned",
         "U11": "never prints, never configures (summary: no uart0_, daif, __bss_*, mmu_enable, build_tables)",
         "U12": "the stack: the deepest chain of frames from usbh_worker_step <= 4,096 bytes, no recursion",
         "K1": "the K range's call graph closed: usb_kbd.o (and usb_ptr.o), the units, am_keymap_modifier, the six worker functions; usbh_dead only from the named mount/unmount/report/tick/hold_poll entry points; eight entry points a tenant",
         "K2": "calls through pointers only in the unit objects, at the literal count per function; none in usb_kbd.o or am_keymap_modifier",
         "K3": "the .text addresses formed in the K range are the four usbh_kbd_cb_* statics, in usbh_kbd_init only (and, with usb_ptr.o, usbh_ptr_cb_mout in usbh_ptr_init only: exactly five)",
         "K4": ".rodata*, .data*, .bss* of size 0 in usb_kbd.o and the four unit objects; their includes and names",
         "K5": "the five objects' compile commands carry the six flags; am_keymap.c -fno-lto",
         "K6": "U5, U7, U8, U9, U11 over the K range (no msr, no cache maintenance, no exclusive/LSE, no peripheral address, no uart0_)",
         "K7": "every adrp of the K range resolves into usbh_state or usbh_dma (or is K3's), but the one of the exception, into k_modifiers",
         "K8": "the call graph of the union (with K8's literal indirect-target table) is acyclic; its heaviest frame path from usbh_worker_step <= 4,096 bytes",
         "X1": "THE EXCEPTION, X1: am_keymap_modifier is a leaf (no call, no indirect transfer)",
         "X2": "THE EXCEPTION, X2: k_modifiers is one 8-byte read-only object (nm -S)",
         "X3": "THE EXCEPTION, X3: am_keymap_modifier holds no store and no atomic (mnemonic prefix st; ld<op>, cas*, swp*)"}


def tool_out(tool, args):
    return subprocess.run([os.environ.get(tool.upper(), tool)] + args, capture_output=True, text=True).stdout


def load_k(bdir, src_root, nm, nmtype):
    """R0573: the K range's inputs from the build directory (CMakeFiles/aminds_rpi4_boot.dir): the six objects' nm and sections, their compile commands, the sources."""
    objp = {}
    for root, _, files in os.walk(bdir):
        for fn in files:
            b = fn[:-3] if fn.endswith(".nm") else (fn[:-2] if fn.endswith(".h") else fn)    # an object, or the fixture's text beside its name (<name>.obj.nm, <name>.obj.h)
            if b.endswith(".c.obj") and (b[:-4] in K_SRC or b[:-4] in K_PTR_SRC or b[:-4] in K_PAD_SRC): objp[b[:-4]] = os.path.join(root, b)
    if "usb_ptr.c" in objp: enable_ptr()        # R0574: a usb-ptr=on build directory
    if "usb_ptr.c" in objp and "am_hid_select.c" in objp: enable_pad()    # R0576 (A5.3 K1): a usb-pad=on build directory
    miss = [u for u in K_SRC if u not in objp]
    if miss: raise SystemExit("[FAIL] the K range's objects are missing from %s: %s" % (bdir, miss))
    objs, defs, glob = {}, {}, {}
    for u, pth in objp.items():
        nmt = open(pth + ".nm").read() if os.path.exists(pth + ".nm") else tool_out("nm", [pth])
        sht = open(pth + ".h").read() if os.path.exists(pth + ".h") else tool_out("objdump", ["-h", pth])
        defs[u] = {m.group(2) for m in re.finditer(r"^[0-9a-f]+\s+([Tt])\s+(\S+)$", nmt, re.M)}
        glob[u] = {m.group(1) for m in re.finditer(r"^[0-9a-f]+\s+T\s+(\S+)$", nmt, re.M)}
        objs[u] = {"sec": [(m.group(1), int(m.group(2), 16)) for m in re.finditer(r"^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s", sht, re.M)]}
    allowed = {base_name(n) for u in glue_objs() + K_UNIT_OBJS for n in defs[u]} | {K_EXC_FN}
    bm = open(os.path.join(bdir, "build.make"), errors="replace").read()
    fl = open(os.path.join(bdir, "flags.make"), errors="replace").read()
    cf = re.search(r"^C_FLAGS = (.*)$", fl, re.M)
    cmds = {}
    for u, pth in objp.items():
        rel = "CMakeFiles/aminds_rpi4_boot.dir/" + os.path.relpath(pth, bdir)
        m = re.search(r"^\t(\S*gcc) (.*) -o %s -c " % re.escape(rel), bm, re.M)
        if m: cmds[u] = m.group(2).replace("$(C_FLAGS)", cf.group(1) if cf else "")
    kk = {n for n in glob["usb_kbd.c"] if n.startswith("usbh_kbd_")}
    kp = {n for n in glob["usb_ptr.c"] if n.startswith("usbh_ptr_")} if PTR[0] else set()
    K = {"allowed": allowed, "kext": kk | kp, "kext_kbd": kk, "kext_ptr": kp, "objs": objs, "cmds": cmds,
         "udefs_keymap": glob["am_keymap.c"], "tsyms": [(n, a, sz) for n, a, sz in nm if nmtype.get(n) in ("T", "t")]}
    srcs = {u: open(os.path.join(src_root, pth), encoding="utf-8").read() for u, pth in K_SRC.items()}
    return K, srcs


def load(dis, nmS, objs_dir, src_root, base_entry_path, bdir=None):
    F = parse_dis(open(dis, errors="replace").read())
    nm, nmtype = [], {}
    for l in open(nmS, errors="replace"):
        p = l.split()
        if len(p) == 4: nm.append((p[3], int(p[0], 16), int(p[1], 16))); nmtype[p[3]] = p[2]
    objs = {}
    for u in UNITS:
        base = os.path.join(objs_dir, u + ".obj")
        nmt = open(base + ".nm").read() if os.path.exists(base + ".nm") else subprocess.run([os.environ.get("NM", "nm"), base], capture_output=True, text=True).stdout
        sht = open(base + ".h").read() if os.path.exists(base + ".h") else subprocess.run([os.environ.get("OBJDUMP", "objdump"), "-h", base], capture_output=True, text=True).stdout
        d = set(m.group(1) for m in re.finditer(r"^[0-9a-f]+\s+[Tt]\s+(\S+)$", nmt, re.M))
        sec = [(m.group(1), int(m.group(2), 16)) for m in re.finditer(r"^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s", sht, re.M)]
        objs[u] = {"def": d, "sec": sec}
    srcd = os.path.join(src_root, "src/hal/rpi4")
    src = {u: open(os.path.join(srcd, u), encoding="utf-8").read() for u in UNITS}
    entry = open(os.path.join(srcd, "smp_entry.S"), encoding="utf-8").read()
    pp = subprocess.run(["cc", "-E", "-P", "-x", "assembler-with-cpp", "-DAM_CORES=1", "-DAM_CORES_FLIP=1", "-DAM_CORES_USB=1", "-I", srcd, "-"],
                        input=entry, capture_output=True, text=True).stdout
    lines, out, skip = entry.split("\n"), [], 0
    for l in lines:
        if re.match(r"^\s*#\s*ifdef\s+AM_CORES_USB\b", l): skip = 1; continue
        if skip:
            if re.match(r"^\s*#\s*if", l): skip += 1
            elif re.match(r"^\s*#\s*endif", l): skip -= 1
            continue
        out.append(l)
    I = {"F": F, "nm": nm, "nmtype": nmtype, "objs": objs, "src": src, "entry_pp": pp, "entry_off": "\n".join(out),
         "base_entry": open(base_entry_path, encoding="utf-8").read()}
    if bdir:
        I["K"], ksrc = load_k(bdir, src_root, nm, nmtype)
        I["src"].update(ksrc); I["kext"] = frozenset(I["K"]["kext"])
    return I


def show(R, I, quiet=False):
    bad = 0
    for k in ["U%d" % i for i in range(1, 13)]:
        extra = (" (%d functions in the range)" % I.get("nrange", 0)) if k == "U3" else ((" (the deepest chain: %d bytes)" % I.get("u12", 0)) if k == "U12" else "")
        if not quiet: print("  [%s] %s %s%s%s" % ("FAIL" if R[k] else "PASS", k, TITLE[k], extra, (": " + "; ".join(R[k][:3])) if R[k] else ""))
        bad += bool(R[k])
    if I.get("K"):
        for k in KROWS:
            extra = (" (%d functions in the K range)" % I.get("nk", 0)) if k == "K1" else ((" (the deepest chain: %d bytes)" % I.get("k8", 0)) if k == "K8" else "")
            if not quiet: print("  [%s] %s %s%s%s" % ("FAIL" if R[k] else "PASS", k, TITLE[k], extra, (": " + "; ".join(R[k][:3])) if R[k] else ""))
            bad += bool(R[k])
    elif not quiet:
        print("  [SKIP] K1-K8, X1-X3: no usb-kbd image (the build directory carries no usb_kbd.c.obj: --bdir)")
    return bad


def clone(I):
    """A copy for one mutant: the listing is shared and each mutation copies the one function it touches (cow); the rest is copied."""
    J = {k: (dict(v) if k == "F" else copy.deepcopy(v)) for k, v in I.items()}
    return J


def cow(J, f):
    if not J.get("_cow", {}).get(f):
        J["F"][f] = {k: (list(v) if k == "ins" else (dict(v) if k == "raw" else v)) for k, v in J["F"][f].items()}
        J.setdefault("_cow", {})[f] = True
    return J["F"][f]


def selftest(I):
    fails = 0
    J0 = clone(I)
    base = rules(J0)
    I["nrange"] = J0.get("nrange", 0); I["nk"] = J0.get("nk", 0); I["k8"] = J0.get("k8", 0)
    if any(base.values()):
        print("  [FAIL] selftest: the identity case does not pass: %s" % {k: v[:1] for k, v in base.items() if v}); return 1
    print("  [PASS] selftest: the identity case passes (%d functions in the worker range%s)" % (I["nrange"], (", %d in the K range" % I["nk"]) if I.get("K") else ""))
    rng = sorted(reach(I["F"], "usbh_worker_step", I.get("kext", frozenset())))
    victim = next(f for f in rng if f.startswith("usbh_enum_"))
    def plant(J, f, op, ops, at=0):
        ins = cow(J, f)["ins"]
        a = ins[at][0]
        ins.insert(at, (a, op, ops)); return J
    def mu1(J):
        J["entry_pp"], k = re.subn(r"(\n[ \t]*cmp[ \t]+x21, #2\n[ \t]*b\.eq[ \t]+smp_flip_worker)(\n[ \t]*cmp[ \t]+x21, #3\n[ \t]*b\.eq[ \t]+smp_usb_worker)", r"\2\1", J["entry_pp"])
        if k != 1: raise SystemExit("selftest: MU1's anchor is missing")
        return J
    def mu2(J):
        ins = cow(J, "uw_loop")["ins"]
        i = next(n for n, x in enumerate(ins) if x[1] == "bl")
        ins.insert(i + 1, ins[i]); return J
    def mu4(J): J["src"]["usb_hub.c"] = J["src"]["usb_hub.c"].replace('#include "usb_cells.h"', '#include "usb_cells.h"\n#include "uart0.h"', 1); return J
    def mu4b(J): J["src"]["usb_enum.c"] += "\nstatic const uint8_t t[4] = { 1, 2, 3, 4 };\n"; return J
    def mu4c(J): J["objs"]["usb_enum.c"]["sec"].append((".rodata.cst16", 0x30)); return J
    def mu5b(J):
        ins = cow(J, "uw_go")["ins"]
        i = next(n for n, x in enumerate(ins) if x[1] == "msr")
        ins.insert(i + 1, ins[i]); return J
    def drop(J, f, pred):
        ins = cow(J, f)["ins"]
        i = next(n for n, x in enumerate(ins) if pred(x)); del ins[i]; return J
    st = I["nm"]
    ro = next((n for n, a, s in st if n.startswith("am_menu_font") or n == "usb0_cfg_names" or n.startswith("g_")), "g_mbox")
    MU = [
        ("MU1 the core-3 branch before the core-2 branch", {"U1"}, mu1),
        ("MU2 a second bl usbh_worker_step in uw_loop", {"U2"}, mu2),
        ("MU3 a bl memset in a range function", {"U3"}, lambda J: plant(J, victim, "bl", "0 <memset>")),
        ("MU4 #include \"uart0.h\" in usb_hub.c", {"U4"}, mu4),
        ("MU4b a static const uint8_t t[4] in usb_enum.c", {"U4"}, mu4b),
        ("MU4c .rodata.cst16 of size 0x30 in usb_enum.c.obj", {"U4"}, mu4c),
        ("MU5a an msr tpidr_el1 in the range", {"U5"}, lambda J: plant(J, victim, "msr", "tpidr_el1, x0")),
        ("MU5b a second msr cntkctl_el1 in the assembly", {"U5"}, mu5b),
        ("MU5c the and #0xfffffffffffdffff removed", {"U5"}, lambda J: drop(J, "uw_go", lambda x: x[1] == "and" and "0xfffffffffffdffff" in x[2])),
        ("MU5d the isb after the msr removed", {"U5"}, lambda J: drop(J, "uw_go", lambda x: x[1] == "isb")),
        ("MU6a a wfe in the range", {"U6"}, lambda J: plant(J, victim, "wfe", "")),
        ("MU6b a blr in the range", {"U6"}, lambda J: plant(J, victim, "blr", "x3")),
        ("MU7 a dc cvac in usbh_enum_*", {"U7"}, lambda J: plant(J, victim, "dc", "cvac, x0")),
        ("MU8 an ldaxr in the range", {"U8"}, lambda J: plant(J, victim, "ldaxr", "w0, [x1]")),
        ("MU9 an adrp of page 0xfe201000", {"U9"}, lambda J: plant(J, victim, "adrp", "x0, fe201000 <__end+0xfd000000>")),
        ("MU10 an adrp of g_mbox", {"U10"}, lambda J: plant(J, victim, "adrp", "x0, %x <g_mbox>" % next((a for n, a, s in st if n == "g_mbox"), 0x1000))),
        ("MU10b an adrp of a .rodata symbol", {"U10"}, lambda J: plant(J, victim, "adrp", "x0, %x <%s>" % (next((a for n, a, s in st if n == ro), 0x2000), ro))),
        ("MU11 a bl uart0_putc", {"U3", "U11"}, lambda J: plant(J, victim, "bl", "0 <uart0_putc>")),
        ("MU12 a frame of 5,000 bytes", {"U12"}, lambda J: plant(J, victim, "sub", "sp, sp, #0x1388")),
    ]
    if I.get("K"):
        sym = {n: (a, s) for n, a, s in st}
        kv = "usbh_kbd_unmount"                   # a K-range function of usb_kbd.o that nothing else depends on
        A = lambda n: sym[n][0]
        adrp_add = lambda J, f, n, at=0: plant(plant(J, f, "add", "x0, x0, #0x%x" % (A(n) & 0xfff), at), f, "adrp", "x0, %x <%s>" % (A(n) & ~0xfff, n), at)
        def flag_mut(u, fl):
            def m(J):
                J["K"]["cmds"][u] = " ".join(t for t in J["K"]["cmds"][u].split() if t != fl); return J
            return m
        def mk4(J): J["K"]["objs"]["am_kbd_state.c"]["sec"].append((".rodata.cst8", 8)); return J
        def mk7b(J):
            ins = cow(J, K_EXC_FN)["ins"]
            i = next(n for n, x in enumerate(ins) if x[1] == "adrp")
            a, op, ops = ins[i]
            ins[i] = (a, op, re.sub(r", ([0-9a-f]+) <.*>$", lambda m: ", %x <k_common>" % (int(m.group(1), 16) - 0x1000), ops)); return J
        def mkx2(J):
            J["nm"] = [(n, a, 16 if n == K_EXC_OBJ else sz) for n, a, sz in J["nm"]]; return J
        MU += [
            ("MK1 a bl usbh_hw_rd32 (a worker function outside the six) in usbh_kbd_unmount", {"K1"}, lambda J: plant(J, kv, "bl", "%x <usbh_hw_rd32>" % A("usbh_hw_rd32"))),
            ("MK1b a bl uart0_putc in the K range", {"K1", "K6"}, lambda J: plant(J, kv, "bl", "0 <uart0_putc>")),
            ("MK1c a second am_keymap.o function (am_keymap_validate) called from the K range", {"K1"}, lambda J: plant(J, kv, "bl", "%x <am_keymap_validate>" % A("am_keymap_validate"))),
            ("MK1d usbh_dead called from usbh_kbd_dead's closure", {"K1", "K8"}, lambda J: plant(J, "usbh_kbd_dead", "bl", "%x <usbh_dead>" % A("usbh_dead"))),
            ("MK2 a blr in usb_kbd.o (usbh_kbd_arm_ok)", {"K2"}, lambda J: plant(J, "usbh_kbd_arm_ok", "blr", "x3")),
            ("MK2b a unit's indirect-transfer count changed (am_packetizer_send +1 blr)", {"K2"}, lambda J: plant(J, "am_packetizer_send", "blr", "x2")),
            ("MK2c a br xN in a function with no budget (am_kbd_mcu_init)", {"K2"}, lambda J: plant(J, "am_kbd_mcu_init", "br", "x3")),
            ("MK3 an adrp+add of a .text symbol outside usbh_kbd_init (usbh_kbd_arm_ok forms usbh_log)", {"K3"}, lambda J: adrp_add(J, "usbh_kbd_arm_ok", "usbh_log")),
            ("MK3b a fifth function address formed in usbh_kbd_init (am_kbd_mcu_key)", {"K3"}, lambda J: adrp_add(J, "usbh_kbd_init", "am_kbd_mcu_key")),
            ("MK4 a .rodata section in a unit object (am_kbd_state.c.obj)", {"K4"}, mk4),
        ]
        for fl in K_FLAGS:
            MU.append(("MK5 %s missing from usb_kbd.c's command" % fl, {"K5"}, flag_mut("usb_kbd.c", fl)))
        MU += [
            ("MK5 -fno-lto missing from am_keymap.c's command", {"K5"}, flag_mut("am_keymap.c", "-fno-lto")),
            ("MK5 -fno-optimize-sibling-calls missing from am_hid_report.c's command", {"K5"}, flag_mut("am_hid_report.c", "-fno-optimize-sibling-calls")),
            ("MK5 -fno-jump-tables missing from am_kbd_state.c's command", {"K5"}, flag_mut("am_kbd_state.c", "-fno-jump-tables")),
            ("MK5 -mno-outline-atomics missing from am_packetizer.c's command", {"K5"}, flag_mut("am_packetizer.c", "-mno-outline-atomics")),
            ("MK5 -fno-tree-loop-distribute-patterns missing from am_hid_mount.c's command", {"K5"}, flag_mut("am_hid_mount.c", "-fno-tree-loop-distribute-patterns")),
            ("MK6 an msr tpidr_el1 in the K range", {"K6"}, lambda J: plant(J, kv, "msr", "tpidr_el1, x0")),
            ("MK7 an adrp of g_mbox in the K range", {"K7"}, lambda J: plant(J, kv, "adrp", "x0, %x <g_mbox>" % next((a for n, a, s in st if n == "g_mbox"), 0x1000))),
            ("MK7b an adrp from am_keymap_modifier to another .rodata object", {"K7"}, mk7b),
            ("MK7c a second function of the K range forming an adrp into k_modifiers", {"K7"}, lambda J: adrp_add(J, kv, K_EXC_OBJ)),
            ("MK7d a store planted in am_keymap_modifier", {"X3"}, lambda J: plant(J, K_EXC_FN, "strb", "w0, [x1]", 3)),
            ("MK8 an inflated frame (am_kbd_mcu_key sub sp, sp, #5000)", {"K8"}, lambda J: plant(J, "am_kbd_mcu_key", "sub", "sp, sp, #0x1388")),
            ("MK8b a cycle: usbh_kbd_cb_tx calls am_packetizer_send", {"K8"}, lambda J: plant(J, "usbh_kbd_cb_tx", "bl", "%x <am_packetizer_send>" % A("am_packetizer_send"))),
            ("MKX1 a bl usbh_log planted in am_keymap_modifier (a leaf no more)", {"X1"}, lambda J: plant(J, K_EXC_FN, "bl", "%x <usbh_log>" % A("usbh_log"))),
            ("MKX2 k_modifiers of size 16", {"X2"}, mkx2),
            ("MKX3 an atomic ldadd planted in am_keymap_modifier (an LSE instruction is K6's too: U8 over the union)", {"K6", "X3"}, lambda J: plant(J, K_EXC_FN, "ldadd", "w0, w1, [x2]", 3)),
        ]
    if I.get("K") and PTR[0]:
        # R0574 (spec MJ-5.9): the FOURTEEN deltas' mutants, one planted per delta, each failing its named rule and no other unless the set is named; the retained MU/MK mutants above run unchanged
        pv = "usbh_ptr_unmount"                  # a K-range function of usb_ptr.o that nothing else depends on
        def mk4b(J): J["K"]["objs"]["am_pad_report.c"]["sec"].append((".rodata.cst8", 8)); return J
        MU += [
            # R0576 (A5.3 K9, N2-1; amended by name 2026-12-01): MK1e is KEPT for the PTR-only image and fixture ({K1}) and INVERTED on a usb-pad=on image, where the walk is a K object: an EXPECTED
            # EMPTY set (the harness fails if any rule fires on it). It pins K1's list selection by the image's option.
            ("MK1e a bl am_hid_descriptor_walk (core 0's unit) in usb_ptr.o" + (" - INVERTED on the pad image: no finding" if PAD[0] else ""), set() if PAD[0] else {"K1"},
             lambda J: plant(J, pv, "bl", "%x <am_hid_descriptor_walk>" % A("am_hid_descriptor_walk"))),
            ("MK1f a bl am_pad_quirk_cpro (core 0's unit) in usb_ptr.o", {"K1"}, lambda J: plant(J, pv, "bl", "0 <am_pad_quirk_cpro>")),
            ("MK1g usbh_dead called from usbh_ptr_dead's closure", {"K1", "K8"}, lambda J: plant(J, "usbh_ptr_dead", "bl", "%x <usbh_dead>" % A("usbh_dead"))),
            ("MK2d a blr in usb_ptr.o (usbh_ptr_arm_ok)", {"K2"}, lambda J: plant(J, "usbh_ptr_arm_ok", "blr", "x3")),
            ("MK2e am_mouse_report_feed's indirect count changed (+1 blr)", {"K2"}, lambda J: plant(J, "am_mouse_report_feed", "blr", "x2")),
            ("MK3c a sixth function address formed (usbh_ptr_init forms am_mouse_report_floor)", {"K3"}, lambda J: adrp_add(J, "usbh_ptr_init", "am_mouse_report_floor")),
            ("MK3d usbh_ptr_cb_mout's address formed in usbh_ptr_report instead of loaded", {"K3"}, lambda J: adrp_add(J, "usbh_ptr_report", "usbh_ptr_cb_mout")),
            ("MK4b a .rodata section in am_pad_report.o", {"K4"}, mk4b),
        ]
        for fl in K_FLAGS:
            MU.append(("MK5b %s missing from usb_ptr.c's command" % fl, {"K5"}, flag_mut("usb_ptr.c", fl)))
        MU += [
            ("MK5b -fno-optimize-sibling-calls missing from am_mouse_report.c's command", {"K5"}, flag_mut("am_mouse_report.c", "-fno-optimize-sibling-calls")),
            ("MK5b -fno-jump-tables missing from am_pad_report.c's command", {"K5"}, flag_mut("am_pad_report.c", "-fno-jump-tables")),
            ("MK6b an msr tpidr_el1 in usb_ptr.o", {"K6"}, lambda J: plant(J, pv, "msr", "tpidr_el1, x0")),
            ("MK7e an adrp of g_mbox in usb_ptr.o", {"K7"}, lambda J: plant(J, pv, "adrp", "x0, %x <g_mbox>" % next((a for n, a, s in st if n == "g_mbox"), 0x1000))),
            ("MK8c an inflated frame (usbh_ptr_report sub sp, sp, #5000)", {"K8"}, lambda J: plant(J, "usbh_ptr_report", "sub", "sp, sp, #0x1388")),
            ("MK8d a cycle: usbh_ptr_cb_mout calls usbh_ptr_report", {"K1", "K8"}, lambda J: plant(J, "usbh_ptr_cb_mout", "bl", "%x <usbh_ptr_report>" % A("usbh_ptr_report"))),
            # DATED NOTE (2026-11-29, Gate 3; spec MJ-5.9 declares MK8d and MK8e as {K8}): usbh_ptr_report and usbh_ptr_hold_poll both reach usbh_dead (the stage guard, MJ-8.4), so a callback that
            # calls either also breaks K1's retained rule "no callback reaches usbh_dead": the declared set is {K1, K8}, the correct reading of the unchanged rules, not a weakening of either. A cycle that
            # reaches no usbh_dead is MK8d2 below ({K8} alone).
            ("MK8d2 a cycle with no usbh_dead: usbh_ptr_cb_mout calls am_mouse_report_feed", {"K8"}, lambda J: plant(J, "usbh_ptr_cb_mout", "bl", "%x <am_mouse_report_feed>" % A("am_mouse_report_feed"))),
            ("MK8e a cycle through the new node: usbh_ptr_cb_mout calls usbh_ptr_hold_poll", {"K1", "K8"}, lambda J: plant(J, "usbh_ptr_cb_mout", "bl", "%x <usbh_ptr_hold_poll>" % A("usbh_ptr_hold_poll"))),
        ]
    if I.get("K") and PTR[0] and PAD[0]:
        # R0576 (ADR-0090 A5.3 K9, spec OP-14; 2026-12-01): one mutant per delta, each failing exactly its named rule (MK1e's inversion is above, in R0574's list)
        def mk4c(J): J["K"]["objs"]["am_hid_select.c"]["sec"].append((".rodata", 8)); return J
        def mk4d(J): J["K"]["objs"]["am_hid_descriptor.c"]["sec"].append((".bss", 4)); return J
        MU += [
            ("MK1h a bl am_pad_quirk_cpro (core 0's unit) from am_hid_select.o", {"K1"}, lambda J: plant(J, "am_hid_select", "bl", "0 <am_pad_quirk_cpro>")),
            ("MK2f a blr in am_hid_select.o (am_hid_select)", {"K2"}, lambda J: plant(J, "am_hid_select", "blr", "x3")),
            ("MK4c a .rodata section in am_hid_select.o", {"K4"}, mk4c),
            ("MK4d a static (.bss) in am_hid_descriptor.o", {"K4"}, mk4d),
        ]
        for u in K_PAD_UNIT_OBJS:
            for fl in K_FLAGS:
                MU.append(("MK5c %s missing from %s's command" % (fl, u), {"K5"}, flag_mut(u, fl)))
        MU += [
            ("MK8f an inflated frame (usbh_ptr_pad_walk sub sp, sp, #5000)", {"K8"}, lambda J: plant(J, "usbh_ptr_pad_walk", "sub", "sp, sp, #0x1388")),
            ("MK8g a cycle through the new node: am_hid_descriptor_walk calls usbh_ptr_pad_walk", {"K8"}, lambda J: plant(J, "am_hid_descriptor_walk", "bl", "%x <usbh_ptr_pad_walk>" % A("usbh_ptr_pad_walk"))),
        ]
    nk = 0
    for name, want, mut in MU:
        J = mut(clone(I))
        R = rules(J); got = {k for k, v in R.items() if v}
        ok = got == want
        print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, sorted(want), "" if ok else " (got %s)" % sorted(got)))
        fails += not ok
    print("selftest: %d of %d mutants fail exactly their rule%s" % (len(MU) - fails, len(MU), "" if not fails else "; %d not as declared" % fails))
    return fails


if __name__ == "__main__":
    a = sys.argv[1:]
    st = "--selftest" in a
    a = [x for x in a if x != "--selftest"]
    bd = None
    if "--bdir" in a:
        k = a.index("--bdir"); bd = a[k + 1]; del a[k:k + 2]
    if len(a) != 5:
        print("usage: usb_worker_scan.py <dis> <nm-S> <objs-dir> <src-root> <base-smp_entry.S> [--bdir <CMakeFiles/aminds_rpi4_boot.dir>] [--selftest]"); sys.exit(2)
    I = load(*a, bdir=bd)
    if st:
        sys.exit(1 if selftest(I) else 0)
    R = rules(I)
    sys.exit(1 if show(R, I) else 0)
