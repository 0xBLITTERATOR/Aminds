#!/usr/bin/env bash
#
# check_cores_board_structure.sh - R0542 Part B (ADR-0081 D10.6, D10.7, D16, D17.3, A-Q1 (xxix), (xlvi), (lxxxiii), (lxxxiv); RATIFIED by
# Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; specs/denise_core1_board.md 6.8; G0 F-J) - THE CORES BOARD
# IMAGES' STRUCTURE, on the sources and (given one) the linked ELF of a cores image. One line per rule, [PASS]/[FAIL]; exit 1 on a failure.
#
#   S1 [ELF] NO WFE AND NO WFI ON CORE 0 IN A COUNTED INTERVAL (ADR-0079 D5.2, ADR-0081 D10.7): every wfe/wfi of the linked image is in
#      park_loop, hang, smp_halt or smp_core0_fatal (core 0's park, halt and fatal routines) or in smp_idle or dw_loop (cores 1-3's idle
#      and the worker's loop, entered only from smp_entry.S), and the code reachable from the stage (guest_run_kickstart, over direct
#      branches) reaches neither smp_idle nor the worker (G0's p_wfe.out showed it satisfiable). Mutant: a wfe in a wait of the machine.
#   S2 THE WIRING (sources):
#      (a) main.c fills g_den_ctx by address-of expressions of g_machine only, all three before smp_rpi4_release_all() (ADR-0081 D2.4);
#      (b) guest_run_kickstart declares the presentation window (am_machine_present_window) before am_machine_cores_start (ADR-0080 D8.4
#          site 8; D15.6);
#      (c) no am_machine_shutdown after a SUCCESSFUL am_machine_cores_start and before the stage's returns (the refused start's own
#          shutdown is legal: N3; A-Q1 (xlvi), G0 F-J);
#      (d) the K wrapper's smp_den_worker_main calls only am_pmu_rpi4_worker_begin, am_cores_worker_step, am_pmu_rpi4_worker_read and
#          smp_den_k.h's k_ee_inc, k_accumulate, k_publish;
#      (e) the stage's machine-facing calls under AM_CORES* are exactly am_machine_cores_start, am_machine_cores_set_class and
#          am_bus_cores_quiesce(&m->bus), once each (D17.3 (c)); board_cores.c names no am_machine_t, no g_machine and no m-> (D17.3 (d));
#      (f) every print of the field loop that does not end the run is the status block or is followed, in its block, by
#          board_cores_k_taint() (D10.6, C2: guest.c's loop sites - the rewind note and the LED-change line; the callbacks' prints are
#          named in the reading, N5, and are outside this check);
#      (g) per image kind (C, H, W, K; guest.c with the AM_CORES* and AMINDS_BOARD_HASH conditionals resolved for the kind): the cores:
#          block (board_cores_status_print) in H, W and K once and in C never, under `#if defined(AM_CORES_FRAME_HASH) ||
#          defined(AM_CORES_SWITCH)` (CE (ii)); every board_cores_fatal_line names its site, the sites being step and status in C, H and W
#          and step, status and switch in K (CD); in K the set_class return is tested for AM_ERROR_WORKER_STALLED before the generic
#          refusal (CD); in H and W the status-drain FATAL path calls bh_flush() before uart0_tx_flush() (CE (i)); AM_CORES_FORCE_WAIT is
#          read by board_cores.c alone (A-Q1 (lxxxiv)).
#   S3 every string literal board_cores.c prints (uart0_puts and bk_puts arguments) is in tests/check_cores_log_grammar.sh's token table.
#   S4 the PMU pair is noinline (its declarations and definitions in am_pmu_rpi4.[ch]); [ELF, K] both are functions of the linked image.
#
#   --selftest  plants each mutant (a wfe in a wait [ELF only]; the descriptor filled after the release; the start before the window; a
#               shutdown after the start; a call outside the K wrapper's list; a fourth machine-facing call; m-> in board_cores.c; the
#               LED line's taint removed; the cores: block under plain AM_CORES; a fatal_line without its site; the set_class tests
#               swapped; the status drain's bh_flush removed; AM_CORES_FORCE_WAIT read in guest.c; a literal not in the token table;
#               noinline dropped) in an in-memory copy and requires its named rule, and no other, to fail; the identity must pass.
# Usage: bash tests/check_cores_board_structure.sh [--selftest] [<aminds_rpi4_boot.elf>]      (the ELF rules run only with an ELF)
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
SELF=0; [ "${1:-}" = "--selftest" ] && { SELF=1; shift; }
ELF="${1:-}"
DIS=""
X="$(mktemp -d "${TMPDIR:-/tmp}/r0542_cbs.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
if [ -n "${ELF}" ]; then
    [ -f "${ELF}" ] || { echo "usage: $0 [--selftest] [<elf>]"; exit 2; }
    "${TCB}/aarch64-none-elf-objdump" -d --no-show-raw-insn "${ELF}" > "${X}/dis" 2>/dev/null || { echo "[FAIL] objdump cannot read ${ELF}"; exit 2; }
    "${TCB}/aarch64-none-elf-nm" "${ELF}" > "${X}/nm" 2>/dev/null || true
    DIS="${X}/dis"
fi
echo "=== R0542 check_cores_board_structure.sh: the cores images' structure (ADR-0081 D10.6-D10.7, D17; SPEC 6.8)$([ -n "${ELF}" ] && echo " - ${ELF}")$([ "${SELF}" -eq 1 ] && echo ', selftest') ==="
exec python3 -I -B - "${ROOT}" "${DIS}" "${X}/nm" "${SELF}" <<'PYEOF'
import ast, collections, os, re, sys

ROOT, DIS, NM, SELF = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4] == "1"
SRC = os.path.join(ROOT, "src/hal/rpi4")
FILES = {"guest.c": os.path.join(SRC, "guest.c"), "main.c": os.path.join(SRC, "main.c"), "board_cores.c": os.path.join(SRC, "board_cores.c"),
         "smp_den_worker_main_k.c": os.path.join(SRC, "smp_den_worker_main_k.c"), "am_pmu_rpi4.c": os.path.join(SRC, "am_pmu_rpi4.c"),
         "am_pmu_rpi4.h": os.path.join(SRC, "am_pmu_rpi4.h"), "grammar": os.path.join(ROOT, "tests/check_cores_log_grammar.sh")}
KINDS = {"C": {"AM_CORES"}, "H": {"AM_CORES", "AM_CORES_FRAME_HASH", "AMINDS_BOARD_HASH"},
         "W": {"AM_CORES", "AM_CORES_FRAME_HASH", "AM_CORES_FORCE_WAIT", "AMINDS_BOARD_HASH"}, "K": {"AM_CORES", "AM_CORES_SWITCH"}}
KNOWN = {"AM_CORES", "AM_CORES_FRAME_HASH", "AM_CORES_FORCE_WAIT", "AM_CORES_SWITCH", "AM_CORES_CHECK", "AMINDS_BOARD_HASH"}
WFE_OK = {"park_loop", "hang", "smp_halt", "smp_core0_fatal", "smp_idle", "dw_loop"}
CORE1 = {"smp_idle", "dw_loop", "dw_run", "smp_den_worker", "smp_den_worker_main"}
# [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"), Amends row 4b; spec revision 5, 10.5: in a USB-host
#  image core 3's worker waits with wfe at uw_loop and uw_idle (smp_usb_worker.S, entered only from smp_idle), so WFE_OK gains them; the stage must
#  reach neither smp_usb_worker nor usbh_worker_step either; --selftest gains a wfe planted in core 0's status-line function usb0_status_field of a
#  USB-host listing (S1 must fail it; run when the given ELF holds it). The text above is not changed.]
WFE_OK |= {"uw_loop", "uw_idle"}
CORE1 |= {"smp_usb_worker", "usbh_worker_step"}
K_CALLS = {"am_pmu_rpi4_worker_begin", "am_cores_worker_step", "am_pmu_rpi4_worker_read", "k_ee_inc", "k_accumulate", "k_publish"}
# the three machine-facing calls of D17.3 (c), and the refused start's own am_machine_shutdown (legal, N3: the machine is not started; S2c
# checks that no other shutdown follows the start)
STAGE_CALLS = collections.Counter({"am_machine_cores_start": 1, "am_machine_cores_set_class": 1, "am_bus_cores_quiesce": 1, "am_machine_shutdown": 1})
C_KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "do"}


def blank(t):
    """comments to spaces, string and char literal contents to 'x' - offsets kept, so structure is read on it and text on the original"""
    out, i, n = list(t), 0, len(t)
    while i < n:
        if t.startswith("/*", i):
            j = t.find("*/", i + 2); j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n": out[k] = " "
            i = j
        elif t.startswith("//", i):
            j = t.find("\n", i); j = n if j < 0 else j
            for k in range(i, j): out[k] = " "
            i = j
        elif t[i] in "\"'":
            q, j = t[i], i + 1
            while j < n and t[j] != q:
                j += 2 if t[j] == "\\" else 1
            for k in range(i + 1, min(j, n)): out[k] = "x"
            i = j + 1
        else:
            i += 1
    return "".join(out)


def match_brace(b, i):
    """b[i] == '{' -> the index of its '}'"""
    d = 0
    for j in range(i, len(b)):
        if b[j] == "{": d += 1
        elif b[j] == "}":
            d -= 1
            if d == 0: return j
    return -1


def func_body(text, name):
    """(start, end) offsets of name's body braces in text, or None"""
    b = blank(text)
    for m in re.finditer(r"\b%s\s*\(" % re.escape(name), b):
        k = m.end() - 1; d = 0
        for j in range(k, len(b)):
            if b[j] == "(": d += 1
            elif b[j] == ")":
                d -= 1
                if d == 0: break
        rest = b[j + 1:]
        mm = re.match(r"\s*\{", rest)
        if mm:
            s = j + 1 + mm.end() - 1
            return s, match_brace(b, s)
    return None


def view(text, defined):
    """text with the conditionals naming only KNOWN macros resolved for `defined`; any other conditional kept whole (both branches)"""
    out, st = [], []   # st: [known, taking, taken_any, parent_active]
    for line in text.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", line)
        active = all(s[1] for s in st)
        if m:
            kw, ex = m.group(1), m.group(2)
            if kw in ("ifdef", "ifndef", "if"):
                val = cond(kw, ex, defined)
                if val is None:
                    st.append([False, True, True, active]); out.append(line if active else ""); continue
                st.append([True, val, val, active]); out.append(""); continue
            if kw == "elif" and st:
                if st[-1][0]:
                    val = cond("if", ex, defined)
                    st[-1][1] = (not st[-1][2]) and bool(val); st[-1][2] = st[-1][2] or bool(val)
                    out.append(""); continue
                out.append(line if st[-1][3] else ""); continue
            if kw == "else" and st:
                if st[-1][0]:
                    st[-1][1] = not st[-1][2]; out.append(""); continue
                out.append(line if st[-1][3] else ""); continue
            if kw == "endif" and st:
                s = st.pop(); out.append(line if (not s[0] and s[3]) else ""); continue
        out.append(line if active else "")
    return "\n".join(out)


def cond(kw, ex, defined):
    """True/False for a conditional over KNOWN macros, None otherwise"""
    ex = re.sub(r"/\*.*?\*/|//.*$", "", ex).strip()
    if kw in ("ifdef", "ifndef"):
        name = ex.split()[0] if ex else ""
        if name not in KNOWN: return None
        return (name in defined) == (kw == "ifdef")
    names = re.findall(r"\bdefined\s*\(?\s*(\w+)\s*\)?", ex)
    if not names or any(n not in KNOWN for n in names): return None
    py = re.sub(r"\bdefined\s*\(?\s*(\w+)\s*\)?", lambda m: str(m.group(1) in defined), ex)
    py = py.replace("&&", " and ").replace("||", " or ").replace("!", " not ")
    if re.search(r"[A-Za-z_]\w*", re.sub(r"\b(True|False|and|or|not)\b", "", py)): return None
    return bool(eval(py))


def calls(text):
    return re.findall(r"\b([A-Za-z_]\w*)\s*\(", blank(text))


def cores_blocks(text):
    """the source text inside conditionals whose directive names an AM_CORES* macro (guest.c's cores wiring)"""
    out, st = [], []
    for line in text.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", line)
        if m:
            if m.group(1) in ("ifdef", "ifndef", "if"): st.append(bool(re.search(r"\bAM_CORES\w*", m.group(2))))
            elif m.group(1) == "endif" and st: st.pop()
            continue
        if any(st): out.append(line)
    return "\n".join(out)


def tokens(gram):
    m = re.search(r"^TOKENS = (\[.*?\])\nWAIT_NAMES", gram, flags=re.S | re.M)
    if not m: return None
    return ast.literal_eval(re.sub(r"#[^\n]*", "", m.group(1)))


def literals(bc):
    src = re.sub(r"/\*.*?\*/|//[^\n]*", " ", bc, flags=re.S)
    lits = set()
    for m in re.finditer(r"\b(?:uart0_puts|bk_puts)\s*\(", src):
        i, depth = m.end(), 1
        while i < len(src) and depth:
            depth += {"(": 1, ")": -1}.get(src[i], 0); i += 1
        lits |= set(bytes(x, "utf-8").decode("unicode_escape") for x in re.findall(r'"((?:\\.|[^"\\])*)"', src[m.end():i - 1]))
    return lits


# ---------------------------------------------------------------- the rules
def s1(dis):
    if dis is None: return None
    funcs, cur, order = collections.defaultdict(list), None, []
    for l in dis.split("\n"):
        m = re.match(r"^[0-9a-f]+ <(.+)>:$", l.strip())
        if m: cur = m.group(1); order.append(cur); continue
        m = re.match(r"^\s*[0-9a-f]+:\s+(\S+)\s*(.*)$", l)
        if m and cur: funcs[cur].append((m.group(1), m.group(2)))
    base = lambda n: re.sub(r"(\.(lto_priv|constprop|isra|part|cold)(\.[0-9]+)?)+$", "", n)
    bad = []
    for f, ins in funcs.items():
        for op, _ in ins:
            if op in ("wfe", "wfi") and base(f) not in WFE_OK:
                bad.append("%s in %s" % (op, f))
    roots = [f for f in funcs if base(f) == "guest_run_kickstart"]
    if not roots: bad.append("guest_run_kickstart is not in the image")
    seen, todo = set(), list(roots)
    while todo:
        f = todo.pop()
        if f in seen or f not in funcs: continue
        seen.add(f)
        for op, a in funcs[f]:
            if op in ("bl", "b") or op.startswith("b.") or op in ("cbz", "cbnz", "tbz", "tbnz"):
                m = re.search(r"<([^>+]+)(\+0x[0-9a-f]+)?>", a)
                if m and m.group(1) != f: todo.append(m.group(1))
    reach = sorted(set(base(f) for f in seen) & CORE1)
    if reach: bad.append("the stage reaches core 1's code: %s" % reach)
    return bad, len(seen)


def s2(T):
    bad = collections.defaultdict(list)
    G, M, BC, KW = T["guest.c"], T["main.c"], T["board_cores.c"], T["smp_den_worker_main_k.c"]
    bm = blank(M)
    # (a)
    rel = bm.find("smp_rpi4_release_all();")
    asg = [(m.start(), m.group(0)) for m in re.finditer(r"\bg_den_ctx\.(pub|repl|cores)\s*=[^;]*;", bm)]
    if len(asg) != 3 or rel < 0 or any(p > rel for p, _ in asg):
        bad["a"].append("g_den_ctx's three words are not all assigned before smp_rpi4_release_all() (%d assignment(s))" % len(asg))
    for p, _ in asg:
        rhs = M[p:M.find(";", p)].split("=", 1)[1].strip()
        if not re.fullmatch(r"\(uint64_t\)\(uintptr_t\)&g_machine\.[\w.]+", rhs):
            bad["a"].append("g_den_ctx is filled with %r, not an address-of expression of g_machine" % rhs)
    # (b), (c): in guest_run_kickstart
    fb = func_body(G, "guest_run_kickstart")
    if fb is None:
        bad["b"].append("guest_run_kickstart not found"); return bad
    body = G[fb[0]:fb[1] + 1]; bb = blank(body)
    pw, cs = bb.find("am_machine_present_window("), bb.find("am_machine_cores_start(")
    if pw < 0 or cs < 0 or pw > cs:
        bad["b"].append("am_machine_present_window (at %d) is not before am_machine_cores_start (at %d)" % (pw, cs))
    m = re.search(r"if\s*\(\s*am_machine_cores_start\s*\(\s*m\s*,\s*&clk\s*\)\s*!=\s*AM_OK\s*\)\s*\{", bb)
    if not m:
        bad["c"].append("the start's refusal test `if (am_machine_cores_start(m, &clk) != AM_OK) {` is not found")
    else:
        e = match_brace(bb, m.end() - 1)
        after = bb[e + 1:]
        if after.count("am_machine_shutdown(") != 0:
            bad["c"].append("am_machine_shutdown is called %d time(s) after a successful am_machine_cores_start" % after.count("am_machine_shutdown("))
    # (d)
    kb = func_body(KW, "smp_den_worker_main")
    if kb is None:
        bad["d"].append("the K wrapper's smp_den_worker_main not found")
    else:
        extra = sorted(set(calls(KW[kb[0]:kb[1] + 1])) - K_CALLS - C_KEYWORDS)
        if extra: bad["d"].append("the K wrapper calls %s, outside its list" % extra)
    # (e)
    cb = cores_blocks(body)
    got = collections.Counter(c for c in calls(cb) if re.match(r"^(am_machine_|am_bus_|am_denise_|am_line_|am_cores_)", c))
    if got != STAGE_CALLS:
        bad["e"].append("the stage's machine-facing calls under AM_CORES* are %s (want exactly %s: the refused start's shutdown is N3's)" % (dict(got), dict(STAGE_CALLS)))
    rs = re.search(r"if\s*\(\s*am_machine_cores_start\s*\(\s*m\s*,\s*&clk\s*\)\s*!=\s*AM_OK\s*\)\s*\{", blank(cb))
    if not rs or "am_machine_shutdown(" not in blank(cb)[rs.end():match_brace(blank(cb), rs.end() - 1)]:
        bad["e"].append("the cores stage's am_machine_shutdown is not inside the refused start's block")
    if not re.search(r"\bam_bus_cores_quiesce\s*\(\s*&m->bus\s*\)", cb):
        bad["e"].append("am_bus_cores_quiesce is not called on &m->bus")
    bbc = blank(BC)
    for pat, what in ((r"\bam_machine_t\b", "am_machine_t"), (r"\bg_machine\b", "g_machine"), (r"\bm->", "m->")):
        if re.search(pat, bbc): bad["e"].append("board_cores.c names %s" % what)
    # (f): the loop's prints
    kv = view(body, KINDS["K"]); kvb = blank(kv)
    lp = re.search(r"for\s*\(\s*;\s*;\s*\)\s*\{", kvb)
    if not lp:
        bad["f"].append("the stage's field loop `for (;;)` is not found")
    else:
        le = match_brace(kvb, lp.end() - 1)
        st = re.search(r"if\s*\(\s*m->timing\.cck\s*>=\s*next_status\s*\)\s*\{", kvb[lp.end():le])
        st_s = lp.end() + st.start() if st else -1
        st_e = match_brace(kvb, lp.end() + st.end() - 1) if st else -1
        sites = set()
        for p in [mm.start() for mm in re.finditer(r"\buart0_puts\s*\(", kvb[:le]) if mm.start() > lp.end()]:
            if st_s <= p <= st_e:
                continue
            # the innermost block holding the print
            d, s = 0, None
            for j in range(p, lp.end() - 1, -1):
                if kvb[j] == "}": d += 1
                elif kvb[j] == "{":
                    if d == 0: s = j; break
                    d -= 1
            e = match_brace(kvb, s)
            blk = kvb[s:e]
            if re.search(r"\breturn\b", blk):
                continue                                   # a halt path: the print ends the run
            sites.add(s)
            if not re.search(r"\bboard_cores_k_taint\s*\(\s*\)\s*;", kvb[p:e]):
                ln = kv[:p].count("\n") + 1
                bad["f"].append("a print of the field loop that does not end the run (guest_run_kickstart line +%d) is not followed by board_cores_k_taint()" % ln)
        T["_sites"] = len(sites)
        if not sites:
            bad["f"].append("no print site found outside the status block (the check reads nothing)")
    # (g): per kind
    for kind, defs in KINDS.items():
        v = view(body, defs); vb = blank(v)
        n_sp = len(re.findall(r"\bboard_cores_status_print\s*\(", vb))
        if n_sp != (0 if kind == "C" else 1):
            bad["g"].append("%s: the cores: block is printed %d time(s) (want %d)" % (kind, n_sp, 0 if kind == "C" else 1))
        sites = re.findall(r"\bboard_cores_fatal_line\s*\(\s*&sr\s*,\s*(BOARD_CORES_SITE_\w+)\s*\)", v)
        n_fl = len(re.findall(r"\bboard_cores_fatal_line\s*\(", vb))
        want = ["BOARD_CORES_SITE_STATUS", "BOARD_CORES_SITE_STEP"] + (["BOARD_CORES_SITE_SWITCH"] if kind == "K" else [])
        if n_fl != len(sites) or sorted(sites) != sorted(want):
            bad["g"].append("%s: board_cores_fatal_line sites %s of %d call(s) (want %s, each naming its site)" % (kind, sorted(sites), n_fl, sorted(want)))
        if kind == "K":
            a, b = vb.find("cs == AM_ERROR_WORKER_STALLED"), vb.find("cs != AM_OK")
            if a < 0 or b < 0 or a > b:
                bad["g"].append("K: the set_class return is not tested for AM_ERROR_WORKER_STALLED before the generic refusal")
        if kind in ("H", "W"):
            m = re.search(r"if\s*\(\s*am_bus_cores_quiesce\s*\(\s*&m->bus\s*\)\s*!=\s*AM_OK\s*\)\s*\{", vb)
            blk = vb[m.end():match_brace(vb, m.end() - 1)] if m else ""
            fl, tx = blk.find("bh_flush();"), blk.find("uart0_tx_flush();")
            if not m or fl < 0 or tx < 0 or fl > tx:
                bad["g"].append("%s: the status drain's FATAL path does not call bh_flush() before uart0_tx_flush()" % kind)
    g_open = None
    for mm in re.finditer(r"\bboard_cores_status_print\s*\(", blank(body)):
        before = body[:mm.start()].split("\n")
        depth = 0
        for line in reversed(before):
            d = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", line)
            if not d: continue
            if d.group(1) == "endif": depth += 1
            elif d.group(1) in ("ifdef", "ifndef", "if"):
                if depth == 0: g_open = (d.group(1) + d.group(2)).strip(); break
                depth -= 1
    if g_open is None or re.sub(r"\s+", "", g_open) != "ifdefined(AM_CORES_FRAME_HASH)||defined(AM_CORES_SWITCH)":
        bad["g"].append("the cores: block's call is under %r, not `#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)`" % g_open)
    readers = []
    for d in ("src", "include"):
        for dp, _, fs in os.walk(os.path.join(ROOT, d)):
            for f in fs:
                if not f.endswith((".c", ".h", ".S")): continue
                rel = os.path.relpath(os.path.join(dp, f), ROOT)
                t = T.get(os.path.basename(rel)) if os.path.basename(rel) in T and rel.startswith("src/hal/rpi4/") else None
                t = t if t is not None else open(os.path.join(dp, f), encoding="utf-8", errors="replace").read()
                if re.search(r"\bAM_CORES_FORCE_WAIT\b", blank(t)): readers.append(rel)
    if readers != ["src/hal/rpi4/board_cores.c"]:
        bad["g"].append("AM_CORES_FORCE_WAIT is read by %s (want board_cores.c alone)" % readers)
    return bad


def s3(T):
    tk = tokens(T["grammar"])
    if tk is None: return ["the grammar checker's TOKENS list is not found"]
    miss = sorted(x for x in literals(T["board_cores.c"]) if x not in tk)
    return ["board_cores.c prints %s, not in the token table" % miss] if miss else []


def s4(T, nm):
    bad = []
    c, h = blank(T["am_pmu_rpi4.c"]), blank(T["am_pmu_rpi4.h"])
    for fn, ret in (("am_pmu_rpi4_worker_begin", "void"), ("am_pmu_rpi4_worker_read", "int")):
        if not re.search(r"__attribute__\s*\(\(\s*noinline\s*\)\)\s*%s\s+%s\s*\([^)]*\)\s*\{" % (ret, fn), c):
            bad.append("%s's definition is not __attribute__((noinline))" % fn)
        if not re.search(r"__attribute__\s*\(\(\s*noinline\s*\)\)\s*%s\s+%s\s*\([^)]*\)\s*;" % (ret, fn), h):
            bad.append("%s's declaration is not __attribute__((noinline))" % fn)
        if nm is not None and "cores-k" in nm.get("_kind", ""):
            if not re.search(r"^[0-9a-f]+ [Tt] %s(\.\S+)?$" % fn, nm["text"], flags=re.M):
                bad.append("%s is not a function of the linked K image" % fn)
    return bad


def run(T, dis, nm, quiet=False):
    res = collections.OrderedDict()
    r1 = s1(dis)
    res["S1"] = None if r1 is None else r1[0]
    b2 = s2(T)
    for k in "abcdefg":
        res["S2" + k] = b2.get(k, [])
    res["S3"] = s3(T)
    res["S4"] = s4(T, nm)
    if not quiet:
        title = {"S1": "no wfe/wfi on core 0's path: only in park_loop, hang, smp_halt, smp_core0_fatal (and smp_idle, dw_loop on cores 1-3); the stage reaches no core-1 code",
                 "S2a": "g_den_ctx filled by address-of expressions of g_machine, before smp_rpi4_release_all()",
                 "S2b": "the presentation window declared before am_machine_cores_start",
                 "S2c": "no am_machine_shutdown after a successful am_machine_cores_start",
                 "S2d": "the K wrapper calls only the pair, am_cores_worker_step and smp_den_k.h's helpers",
                 "S2e": "the stage's machine-facing calls exactly cores_start, cores_set_class, bus_cores_quiesce(&m->bus); board_cores.c names no machine",
                 "S2f": "every print of the field loop that does not end the run is the status block or followed by board_cores_k_taint()",
                 "S2g": "per kind: the cores: block (H W K, guarded), the FATAL sites, the switch's stall test first, bh_flush in H/W, AM_CORES_FORCE_WAIT in board_cores.c alone",
                 "S3": "every literal board_cores.c prints is in the grammar's token table",
                 "S4": "the PMU pair is noinline (and, in a K image, two functions of the linked image)"}
        for r, v in res.items():
            if v is None:
                print("  [SKIP] %s %s (no ELF given)" % (r, title[r]))
            elif v:
                print("  [FAIL] %s %s: %s" % (r, title[r], "; ".join(v[:4])))
            else:
                extra = (" (%d functions reachable from the stage)" % r1[1]) if r == "S1" and r1 else ((" (%d loop print site(s))" % T.get("_sites", 0)) if r == "S2f" else "")
                print("  [PASS] %s %s%s" % (r, title[r], extra))
    return res


def selftest(T0, dis, nm):
    def sub(f, old, new, cnt=1):
        def g(T):
            assert old in T[f], ("anchor missing", f, old[:60])
            T = dict(T); T[f] = T[f].replace(old, new, cnt); return T
        return g
    M = [
        ("the descriptor filled after the release", "S2a", sub("main.c", "    g_den_ctx.cores = (uint64_t)(uintptr_t)&g_machine.cores;\n#endif\n#ifdef AMINDS_SMP\n    smp_rpi4_release_all();",
                                                              "#endif\n#ifdef AMINDS_SMP\n    smp_rpi4_release_all();\n    g_den_ctx.cores = (uint64_t)(uintptr_t)&g_machine.cores;")),
        ("the descriptor filled with a machine read", "S2a", sub("main.c", "g_den_ctx.repl = (uint64_t)(uintptr_t)&g_machine.denise.replayed_serial;", "g_den_ctx.repl = (uint64_t)g_machine.denise.replayed_serial;")),
        ("the start before the window", "S2b", sub("guest.c", "    /* R0532 (ADR-0072 A1.D3): the copy range the sink reads, declared before the first step */",
                                                   "    (void)am_machine_cores_start(m, NULL);\n    /* R0532 (ADR-0072 A1.D3): the copy range the sink reads, declared before the first step */")),
        ("a shutdown after a successful start", "S2c", sub("guest.c", "            uart0_tx_flush();   /* R0483: the loop that drained the ring is ending */\n            return 2;",
                                                          "            uart0_tx_flush();   /* R0483: the loop that drained the ring is ending */\n            (void)am_machine_shutdown(m);\n            return 2;")),
        ("a call outside the K wrapper's list", "S2d", sub("smp_den_worker_main_k.c", "    if (n != 0u) {\n        k_publish();", "    (void)am_cores_worker_run(c);\n    if (n != 0u) {\n        k_publish();")),
        ("a fourth machine-facing call in the cores stage", "S2e", sub("guest.c", "                board_cores_status_print(&o);", "                (void)am_bus_cores_drain_switch(&m->bus);\n                board_cores_status_print(&o);")),
        ("m-> in board_cores.c", "S2e", sub("board_cores.c", "void board_cores_k_taint(void)\n{", "static unsigned bc_peek(const struct am_machine *m) { return m->initialized; }\nvoid board_cores_k_taint(void)\n{")),
        ("the LED line's taint removed", "S2f", sub("guest.c", "                board_cores_k_taint();   /* R0542 (ADR-0081 D10.6) */\n", "")),
        ("the cores: block under plain AM_CORES (image C prints it)", "S2g", sub("guest.c", "#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)\n            {   /* R0542 (ADR-0081 D7.1-D7.2",
                                                                               "#if defined(AM_CORES)\n            {   /* R0542 (ADR-0081 D7.1-D7.2")),
        ("a fatal_line without its site constant", "S2g", sub("guest.c", "board_cores_fatal_line(&sr, BOARD_CORES_SITE_STATUS);", "board_cores_fatal_line(&sr, 1u);")),
        ("the set_class tests swapped", "S2g", sub("guest.c", "                        if (cs == AM_ERROR_WORKER_STALLED) {", "                        if (cs != AM_OK && cs != AM_ERROR_WORKER_STALLED) {\n                            board_cores_k_class_fatal(watch.fields);\n                        }\n                        if (cs == AM_ERROR_WORKER_STALLED) {")),
        ("the status drain's bh_flush removed", "S2g", sub("guest.c", "                bh_flush();     /* ADR-0081 A-Q1 (xliv), CE (i): the hash images' halt paths drain the RAM buffer first */\n", "")),
        ("AM_CORES_FORCE_WAIT read in guest.c", "S2g", sub("guest.c", "#ifdef AM_CORES\n#include \"board_cores.h\"", "#ifdef AM_CORES_FORCE_WAIT\n#endif\n#ifdef AM_CORES\n#include \"board_cores.h\"")),
        ("a printed literal not in the token table", "S3", sub("board_cores.c", "    bk_puts(\" wk=\");", "    bk_puts(\" wake=\");")),
        ("noinline dropped from the pair's begin", "S4", sub("am_pmu_rpi4.c", "__attribute__((noinline)) void am_pmu_rpi4_worker_begin(void)\n{", "void am_pmu_rpi4_worker_begin(void)\n{")),
    ]
    fails = 0
    base = run(T0, dis, nm, quiet=True)
    if any(v for v in base.values() if v):
        print("  [FAIL] selftest: the identity does not pass: %s" % {k: v[:1] for k, v in base.items() if v}); fails += 1
    else:
        print("  [PASS] selftest: the identity passes")
    for name, rule, mut in M:
        r = run(mut(T0), dis, nm, quiet=True)
        failed = sorted(k for k, v in r.items() if v)
        ok = failed == [rule]
        print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, rule if ok else failed, "" if ok else " (want %s alone)" % rule))
        fails += 0 if ok else 1
    if dis is not None:
        m = re.search(r"^([0-9a-f]+ <am_machine_step[^>]*>:\n(?:.*\n){3})", dis, flags=re.M)
        victim = m.group(1).split("\n")[0] if m else None
        if victim is None:
            m = re.search(r"^[0-9a-f]+ <(guest_run_kickstart[^>]*)>:$", dis, flags=re.M); victim = m.group(0) if m else None
        d2 = dis.replace(victim, victim + "\n  ffffffff:\twfe", 1) if victim else dis
        r = run(T0, d2, nm, quiet=True)
        failed = sorted(k for k, v in r.items() if v)
        ok = failed == ["S1"]
        print("  [%s] selftest: mutant 'a wfe in a wait of core 0's path (%s)' fails %s" % ("PASS" if ok else "FAIL", victim.split("<")[1].rstrip(">:") if victim else "?", "S1" if ok else failed))
        fails += 0 if ok else 1
        # [R0568, spec 10.5: the same mutant in a USB-host listing, in core 0's status-line function]
        m = re.search(r"^[0-9a-f]+ <usb0_status_field>:$", dis, flags=re.M)
        if m:
            d3 = dis.replace(m.group(0), m.group(0) + "\n  ffffffff:\twfe", 1)
            r = run(T0, d3, nm, quiet=True)
            failed = sorted(k for k, v in r.items() if v)
            ok = failed == ["S1"]
            print("  [%s] selftest: mutant 'a wfe in core 0's usb0_status_field (a USB-host listing)' fails %s" % ("PASS" if ok else "FAIL", "S1" if ok else failed))
            fails += 0 if ok else 1
    print("selftest: %s" % ("every mutant killed by its rule alone" if not fails else "%d case(s) not as declared" % fails))
    return fails


T = {k: open(p, encoding="utf-8", errors="replace").read() for k, p in FILES.items()}
dis = open(DIS, encoding="utf-8", errors="replace").read() if DIS else None
nm = None
if DIS:
    elfdir = os.path.dirname(DIS)
    nm = {"text": open(NM).read() if os.path.exists(NM) else "", "_kind": "cores-k" if re.search(r"<am_pmu_rpi4_worker_begin", dis) else ""}
if SELF:
    sys.exit(1 if selftest(T, dis, nm) else 0)
res = run(T, dis, nm)
sys.exit(1 if any(v for v in res.values() if v) else 0)
PYEOF
