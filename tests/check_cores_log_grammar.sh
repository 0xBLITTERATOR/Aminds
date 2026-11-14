#!/usr/bin/env bash
#
# check_cores_log_grammar.sh - R0542 (ADR-0081 D7, D8.1, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a;
# A-Q3 c."; specs/denise_core1_board.md 5.1, 5.3, 5.4) - THE CAPTURE GRAMMAR OF THE CORES IMAGES. It must pass on a capture BEFORE the
# capture is committed (R0534's A9 rule). Part A holds the H and W parts; the K parts ([CK], [CH]) are R0542 Part B's (commit B3).
#
#   1. R0535's rules (G1-G5, ST, W1, W2) and R0539's (G6 and the class of a boot), by running R0539's checker
#      (releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh, which carries R0535's regular expressions verbatim) UNEDITED on a copy of
#      the capture in which each status line's ` cores:` tail - the line's last field (SPEC 5.1) - is removed: R0535's "after ST only W1s
#      then W2s" tail rule is thereby kept as written. Neither R0535's nor R0539's checker is edited.
#   2. the ` cores:` block (5.1): in a boot whose banner holds ` smp-cores=on` and one of ` board-hash=on`, ` cores-fw=on`, ` cores-k=on`,
#      every status line ends with exactly one
#        ` cores: kind=(h|w|k) fqw=N ww=N wws=N mw=N fqt=N wwt=N mwt=N pend=N stkhw=N`
#      kind agreeing with the banner (h: board-hash=on without cores-fw=on; w: cores-fw=on; k: cores-k=on); fqw, ww, wws, mw, fqt, wwt, mwt
#      non-decreasing across the boot's status lines (cumulative since am_machine_cores_start). Image C (smp-cores=on and none of the three)
#      and every boot without smp-cores=on print no ` cores:` field.
#   3. [BF] (D8.1): in a cores hash boot (smp-cores=on and board-hash=on), every line beginning "[BF] " is
#        `[BF] <n> <16 hex> <lines> <16 hex check>`, its check FNV-1a 64 of the text before its last space, n continuous from 0; no [BF]
#      line in any other boot.
#   4. the FATAL lines (5.3): every line beginning "FATAL cores-" is
#        `FATAL cores-stall wait=(fq|merge|wrap|drain-reset|drain-sink|drain-switch|quiesce|lock) awaited=N replayed=N pub=N bus=N paula=N
#         pending=N elapsed=N site=(step|status|switch)` with ` lock=[012] holder=[12]` present iff wait=lock,
#      or `FATAL cores-class refused class=[PS] field=N`; and `[R0542 KS] [FAIL] am_machine_cores_start` may end a cores boot. A capture
#      that ends at one of them passes if every line before it is in the grammar, and the verdict says so (the sitting rule makes it a
#      stop). The elapsed ticks are also printed in cycles (x 27.91) and ms.
#   5. the OFF-boot rule: no ` cores:`, no [CK], no [BF], no FATAL cores- line in a boot whose banner lacks ` smp-cores=on`.
#   7. R0542 Part B (ADR-0081 D7.3, D9.2; SPEC 5.2): in a K boot (cores-k=on) every status line is followed AT ONCE by exactly three lines,
#        `[CK] <t> P n=N lines=N cyc=N ticks=N tmed=N tp95=N tmax=N ev=N/N/N/N/N/N fq=N/N ww=N/N mw=N/N lag=N/N wk=N ee=N <check>`, the
#        same with S, and `[CK] <t> 1 rp=N bt=N bc=(N|-) ev=(N/N/N/N/N/N|-/-/-/-/-/-) worst=N/N k1=(ok|void|pending) pm=0x<8 HEX>
#        snap=(ok|torn|span) <check>`, <t> the status line's own t; after those of the FIRST status line labelled t=200, one
#        `[CH] 200 P n=N bins=N( <lower edge>:<count>)* <check>` (non-empty bins of 1,024 cycles, ascending, k pairs, counts summing to n).
#      Each <check> is FNV-1a 64 of the text before it ([BH]'s rule). In a non-torn [CK] 1 line bc and ev are `-` iff k1 is not ok; a
#      `snap=torn` line prints no number it did not read (`rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0`, N4). No [CK] or [CH] line anywhere
#      else, and none in an H, W, C or OFF boot. A capture that ends inside a status line's [CK] block (the power-off at the stop time)
#      passes, and the verdict says so.
# A capture that ends early passes if every line it has is in the grammar and in order; the verdict says so.
#
#   1b. THE t=60 STATUS LINE (R0542 Gate 3 part B, a defect of part A found and fixed - recorded): at t = 60 s ks_on_status prints ADR-0056
#      D8's run-end block (R0454: "\n", the [R0454 KS] D8 lines, their indented continuations, the audio delivery line, each ending with a
#      newline) BEFORE it returns, so the stage's ` cores:` block - printed after on_status returns, before the newline (SPEC 5.1) - lands on
#      a line of its own, after that block. Such a line - exactly a cores: block, preceded only by [R0454 KS] lines and 8-space
#      continuations back to a status line that has no block - is that status line's last field: the status line is rejoined with it, at
#      the block's place (so a K image's [CK] lines follow it), and the verdict says so. A lone block anywhere else still fails.
#   6. R0542, Francesco's ruling 2026-10-12 ("R0542 riga tagliata: a."): the capture's LAST line, if the file does not end with a newline, is
#      the cut of the power-off: it is set aside (its bytes and first characters are printed as a note) and the grammar is checked on
#      everything before it. Only the final line and only when unterminated: the same line with its newline, and a cut line anywhere
#      else, are grammar failures as before. (tools/board_compare.sh sets the same tail aside for the comparison.)
#   8. R0542 A1 (ADR-0081 Amendment A1 D21.2, RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."):
#      the banner token ` cores-depth=32` (the W image's working depth) is accepted in a W banner (smp-cores=on and cores-fw=on) and fails
#      in any other image's; no other ` cores-depth=` value exists. A W banner without it is in the grammar (the old W captures of
#      2026-10-12 stay readable); the sitting (b) readers, not this checker, require it on a W boot of the pair.
#
# --selftest: the token table (every literal board_cores.c and the stage print for these lines) checked against the regular expressions,
# every string literal board_cores.c prints required to be in the table, then the mutants of SPEC 5.4 that concern H and W, each a
# synthetic capture built here that must FAIL (and the identity H and W captures, and a capture ending at a FATAL, that must PASS).
# Usage: bash tests/check_cores_log_grammar.sh <capture>|--selftest       exit 0 pass, 1 grammar failure, 2 usage
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
R0539="${ROOT}/releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh"
[ -f "${R0539}" ] || { echo "[FAIL] R0539's checker is missing: ${R0539}"; exit 2; }
F="${1:-}"
[ "${F}" = "--selftest" ] || [ -f "${F}" ] || { echo "usage: $0 <capture-file>|--selftest"; exit 2; }
exec python3 -I -B - "${F}" "${R0539}" "${ROOT}" <<'PYEOF'
import os, re, subprocess, sys, tempfile

ARG, R0539, ROOT = sys.argv[1], sys.argv[2], sys.argv[3]
N = r"[0-9]+"
CORES = r" cores: kind=(h|w|k) fqw=(%s) ww=(%s) wws=(%s) mw=(%s) fqt=(%s) wwt=(%s) mwt=(%s) pend=(%s) stkhw=(%s)$" % ((N,) * 9)
WAITS = "fq|merge|wrap|drain-reset|drain-sink|drain-switch|quiesce|lock"
# [R0555 / ADR-0085 D3, D9.1, D2.6 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): the wrap wait is removed - its name stays in
# am_cores_wait_name and in the token table (retired), and a FATAL line naming it no longer parses; [CK] lines carry ` sw=N/T` after mw
# (D8.1: drain-switch's calls and ticks, optional so that the pre-R0555 captures still parse). Amended where it lives. Was: wait=wrap accepted.]
LIVE_WAITS = "fq|merge|drain-reset|drain-sink|drain-switch|quiesce|lock"
FATAL_STALL = r"^FATAL cores-stall wait=(%s) awaited=%s replayed=%s pub=%s bus=%s paula=%s pending=%s elapsed=(%s) site=(step|status|switch)( lock=[012] holder=[12])?$" % ((LIVE_WAITS,) + (N,) * 7)
FATAL_CLASS = r"^FATAL cores-class refused class=[PS] field=%s$" % N
START_FAIL = r"^\[R0542 KS\] \[FAIL\] am_machine_cores_start$"
BF = r"^\[BF\] (%s) ([0-9a-f]{16}) (%s) ([0-9a-f]{16})$" % (N, N)
CKC = (r"^\[CK\] (%s) (P|S) n=(%s) lines=(%s) cyc=(%s) ticks=(%s) tmed=(%s) tp95=(%s) tmax=(%s)(?: tmaxf=[0-9]+ nb=[0-9]+@[0-9]+)? ev=%s/%s/%s/%s/%s/%s fq=%s/%s ww=%s/%s mw=%s/%s "
       r"(?:sw=%s/%s )?(?:pw=[0-9]+/[0-9]+/[0-9]+ )?lag=%s/%s wk=%s ee=(%s) ([0-9a-f]{16})$") % ((N,) * 26)
CK1 = (r"^\[CK\] (%s) 1 rp=(%s) bt=(%s) bc=(%s|-) ev=((?:%s/%s/%s/%s/%s/%s)|-/-/-/-/-/-) worst=(%s)/(%s) k1=(ok|void|pending) pm=0x([0-9A-F]{8}) "
       r"snap=(ok|torn|span) ([0-9a-f]{16})$") % ((N,) * 12)
CH = r"^\[CH\] 200 P n=(%s) bins=(%s)((?: %s:%s)*) ([0-9a-f]{16})$" % ((N,) * 4)
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
# the token table: every literal the C prints for these lines (board_cores.c; guest.c's start-failure line), and the wait names
# am_cores_wait_name gives (am_cores.c). Checked against the expressions above by --selftest.
TOKENS = [" cores: kind=h", " cores: kind=w", " cores: kind=k", " fqw=", " ww=", " wws=", " mw=", " fqt=", " wwt=", " mwt=", " pend=", " stkhw=",
          "FATAL cores-stall wait=", " awaited=", " replayed=", " pub=", " bus=", " paula=", " pending=", " elapsed=", " site=",
          "step", "status", "switch", " lock=", " holder=", "\n", "[R0542 KS] [FAIL] am_machine_cores_start\n",
          # R0542 Part B (SPEC 5.2, 5.3): the K image's [CK], [CH] and FATAL cores-class literals (board_cores.c, bk_puts and uart0_puts)
          "[CK] ", " P n=", " S n=", " lines=", " cyc=", " ticks=", " tmed=", " tp95=", " tmax=", " ev=", "/", " fq=", " lag=", " wk=", " ee=", " ",
          " sw=",   # [R0555 / ADR-0085 D8.1]
          " tmaxf=", " nb=", "@", " pw=",   # [R0558 / ADR-0085 A3 S1, RATIFIED 2026-11-14: the S1 image's optional tokens (the K reader checks the banner's cores-k-probe=on)]
          " 1 rp=", " bt=", " bc=", "-", " ev=-/-/-/-/-/-", " worst=", " k1=", "ok", "void", "pending", " pm=0x", " snap=ok", " snap=span",
          " snap=torn", " 1 rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0 k1=", "[CH] 200 P n=", " bins=", ":",
          "FATAL cores-class refused class=", "P", "S", " field="]
WAIT_NAMES = WAITS.split("|")


def fnv(b):
    h = 0xcbf29ce484222325
    for x in b:
        h ^= x
        h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return h


def ck_line(l, k, t):
    """7: '' if l is the [CK] (k = P, S, 1) or [CH] (k = H) line owed for the status line labelled t, else why not"""
    name = {"P": "[CK] %d P" % t, "S": "[CK] %d S" % t, "1": "[CK] %d 1" % t, "H": "[CH] 200 P"}[k]
    rx = {"P": CKC, "S": CKC, "1": CK1, "H": CH}[k]
    m = re.match(rx, l)
    if not m:
        return "a %s line was due, got %r" % (name, l[:100])
    pre = l[:l.rfind(" ")]
    if "%016x" % fnv(pre.encode()) != l[l.rfind(" ") + 1:]:
        return "%s fails its check" % name
    if k in ("P", "S", "1") and int(m.group(1)) != t:
        return "a %s line was due, got t=%s" % (name, m.group(1))
    if k in ("P", "S") and m.group(2) != k:
        return "a %s line was due, got class %s" % (name, m.group(2))
    if k == "1":
        bc, ev, k1, snap = m.group(4), m.group(5), m.group(8), m.group(10)
        if snap == "torn":
            if (m.group(2), m.group(3), bc, ev, m.group(6), m.group(7)) != ("0", "0", "-", "-/-/-/-/-/-", "0", "0"):
                return "%s snap=torn prints a number it did not read (N4: rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0)" % name
        elif (bc == "-") != (k1 != "ok") or (ev == "-/-/-/-/-/-") != (k1 != "ok"):
            return "%s: bc and ev are '-' iff k1 is not ok (k1=%s bc=%s ev=%s)" % (name, k1, bc, ev)
    if k == "H":
        pairs = [tuple(int(x) for x in p.split(":")) for p in m.group(3).split()]
        edges = [e for e, _ in pairs]
        if len(pairs) != int(m.group(2)) or sum(c for _, c in pairs) != int(m.group(1)) or edges != sorted(set(edges)) \
                or any(e % 1024 or e > 262144 or c == 0 for e, c in pairs):
            return "[CH] 200 P: bins=%s with %d pair(s), counts summing to %d for n=%s, edges %s (non-empty 1,024-cycle bins, ascending, summing to n)" % (
                m.group(2), len(pairs), sum(c for _, c in pairs), m.group(1), edges[:6])
    return ""


def rejoin(rows, notes):
    """1b: a line that is exactly a cores: block, after the t=60 D8 block, is the last field of the status line before that block"""
    out, i = list(rows), 0
    while i < len(out):
        n, l = out[i]
        if l.startswith(" cores: kind="):
            j = i - 1
            while j >= 0 and (out[j][1].startswith("[R0454 KS] ") or out[j][1].startswith("        ")):
                j -= 1
            if 0 <= j < i - 1 and out[j][1].startswith("[R0449 KS] t=") and " cores:" not in out[j][1]:
                sn, sl = out[j]
                notes.append("line %d: the cores: block of the status line at line %d, printed after ks_on_status's t=60 D8 block (%d line(s)) - rejoined"
                             % (n, sn, i - j - 1))
                out = out[:j] + out[j + 1:i] + [(sn, sl + l)] + out[i + 1:]
                continue
        i += 1
    return out


# R0542, Francesco's decision D1 (2026-10-12, "R0542 seduta b: D1 a"): picocom's OWN text is not board output. Its header at the very start of
# the capture (26 lines, "picocom v3.1" through "Terminal ready", the port line's device the only variable word) and its closing block at the very
# end ("\r\n", "Terminating...", "Skipping tty reset...", "Thanks for using picocom", each line ending with a newline) are removed, matched by
# exact text and only there; a line like these anywhere else is a board line. The cut-tail rule then applies unchanged to what is left.
PC_HDR = ["picocom v3.1", "", "port is        : ", "flowcontrol    : none", "baudrate is    : 115200", "parity is      : none", "databits are   : 8",
          "stopbits are   : 1", "escape is      : C-a", "local echo is  : no", "noinit is      : no", "noreset is     : no", "hangup is      : no",
          "nolock is      : no", "send_cmd is    : sz -vv", "receive_cmd is : rz -vv -E", "imap is        : ", "omap is        : ",
          "emap is        : crcrlf,delbs,", "logfile is     : none", "initstring     : none", "exit_after is  : not set", "exit is        : no", "",
          "Type [C-a] [C-h] to see available commands", "Terminal ready"]
PC_TRL = ["Terminating...", "Skipping tty reset...", "Thanks for using picocom"]
PC_PORT = re.compile(r"^port is        : /dev/[A-Za-z0-9_./-]+$")


def pc_line_ok(i, l):
    l = l.rstrip("\r")
    return PC_PORT.match(l) is not None if i == 2 else l == PC_HDR[i]


def strip_picocom(raw):
    """(raw without picocom's header at its start and closing block at its end, the notes): exact text, only at the start and the end"""
    notes = []
    ls = raw.split("\n")
    h0 = 0                                                          # PC-START: the header is the capture's first 26 lines
    if len(ls) > h0 + len(PC_HDR) and all(pc_line_ok(i, ls[h0 + i]) for i in range(len(PC_HDR))):   # PC-EXACT-H: every line, byte for byte
        ls = ls[:h0] + ls[h0 + len(PC_HDR):]
        notes.append("picocom header removed (not board output): %d lines" % len(PC_HDR))
    t0 = len(ls) - 5                                                # PC-END: the board's last chunk, the three lines, the piece after the last newline
    if t0 >= 0 and [x.rstrip("\r") for x in ls[t0 + 1:t0 + 4]] == PC_TRL and ls[t0 + 4:] == [""]:   # PC-EXACT-T: every line, and nothing after
        pre = "\n".join(ls[:t0 + 1])
        raw = pre[:-1] if pre.endswith("\r") else pre              # the "\r\n" picocom prints before "Terminating..." goes with the block
        notes.append("picocom trailer removed (not board output): %d lines" % len(PC_TRL))
    else:
        raw = "\n".join(ls)
    return raw, notes


PICO_NOTES = []   # the notes of the last check() (the selftest reads them)


def check(path, quiet=False):
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
    raw, pnotes = strip_picocom(raw)                              # D1: picocom's own header and closing block, first
    PICO_NOTES[:] = pnotes
    tail = ""
    if raw != "" and not raw.endswith("\n"):                      # CT-UNTERMINATED: only a file that does not end with a newline
        k = raw.rfind("\n") + 1
        raw, tail = raw[:k], raw[k:]                                # CT-LASTONLY: only the final line
    lines = [l.rstrip("\r") for l in raw.split("\n")]
    if lines and lines[-1] == "":
        lines = lines[:-1]
    fail, notes, summary = [], [], []
    rows = rejoin(list(enumerate(lines, 1)), notes)              # 1b: the t=60 status line's block, after the D8 block
    # 1. R0535's and R0539's rules, on the capture with the cores: tails removed
    stripped = [re.sub(CORES, "", l) if l.startswith("[R0449 KS] t=") else l for _, l in rows]
    fd, tmp = tempfile.mkstemp(prefix="r0542_gram.", suffix=".log")
    os.write(fd, ("\n".join(stripped) + "\n").encode("utf-8", errors="replace")); os.close(fd)
    r = subprocess.run(["bash", R0539, tmp], capture_output=True, text=True)
    os.unlink(tmp)
    if r.returncode != 0:
        fail += ["R0535/R0539: " + l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l] or ["R0535/R0539: exit %d" % r.returncode]
    # per boot
    boots, cur = [], None
    for n, l in rows:
        m = BANNER.match(l)
        if m:
            cur = {"name": m.group(1), "toks": m.group(2).split(), "cfg": m.group(2), "body": []}
            boots.append(cur); continue
        if cur is None:
            if " cores:" in l or l.startswith(("[BF] ", "[CK] ", "FATAL cores-")):
                fail.append("line %d: cores output before any banner" % n)
            continue
        cur["body"].append((n, l))
    for b in boots:
        t = b["toks"]
        cores = "smp-cores=on" in t
        hashb = cores and "board-hash=on" in b["cfg"]
        kind = "k" if "cores-k=on" in t else ("w" if "cores-fw=on" in t else ("h" if "board-hash=on" in b["cfg"] else None))
        printing = cores and kind is not None
        dep = [x for x in t if x.startswith("cores-depth=")]   # 8 (R0542 A1): the working-depth token, W only, value 32 only
        if dep and not (cores and "cores-fw=on" in t and "cores-k=on" not in t and dep == ["cores-depth=32"]):
            fail.append("banner of %s: %s is the W image's token alone (ADR-0081 A1 D21.2: cores-depth=32 in a banner with smp-cores=on and cores-fw=on)" % (b["name"], " ".join(dep)))
        kboot = printing and kind == "k"
        prev, nst, nbf, ended = None, 0, 0, None
        expect, ch_seen, nck = [], False, 0                       # 7: the [CK] block a K status line owes, in order
        for n, l in b["body"]:
            if ended is not None:
                fail.append("line %d: a line after the capture's stop line (line %d)" % (n, ended)); break
            if expect:
                want_k, want_t = expect.pop(0)
                why = ck_line(l, want_k, want_t)
                if why:
                    fail.append("line %d: %s" % (n, why)); expect = []; continue
                nck += 1
                if want_k == "H":
                    ch_seen = True
                continue
            if l.startswith("[R0449 KS] t="):
                nst += 1
                m = re.search(CORES, l)
                if " cores:" in l and not cores:
                    fail.append("line %d: a cores: field in a boot without smp-cores=on (%s)" % (n, b["name"])); continue
                if not printing:
                    if " cores:" in l:
                        fail.append("line %d: a cores: field in image C (smp-cores=on and none of board-hash=on, cores-fw=on, cores-k=on)" % n)
                    continue
                if l.count(" cores:") != 1 or not m:
                    fail.append("line %d: the status line does not end with exactly one cores: block: %r" % (n, l[l.find(" cores:"):][:120] if " cores:" in l else "(none)")); continue
                if m.group(1) != kind:
                    fail.append("line %d: kind=%s, the banner says %s" % (n, m.group(1), kind))
                if kboot:
                    st_t = int(re.match(r"^\[R0449 KS\] t=([0-9]+)s", l).group(1))
                    expect = [("P", st_t), ("S", st_t), ("1", st_t)] + ([("H", 200)] if st_t == 200 and not ch_seen else [])
                vals = [int(m.group(i)) for i in range(2, 9)]
                if prev is not None:
                    for name, a, c in zip(("fqw", "ww", "wws", "mw", "fqt", "wwt", "mwt"), prev, vals):
                        if c < a:
                            fail.append("line %d: %s decreased (%d after %d): the counters are cumulative since the start" % (n, name, c, a))
                prev = vals
                continue
            if " cores:" in l:
                fail.append("line %d: a cores: block outside a status line" % n)
            if l.startswith("[BF] "):
                if not hashb:
                    fail.append("line %d: a [BF] line in a boot that is not a cores hash image (%s)" % (n, b["name"])); continue
                m = re.match(BF, l)
                if not m:
                    fail.append("line %d: a [BF] line not in the grammar: %r" % (n, l[:90])); continue
                pre = l[:l.rfind(" ")]
                if "%016x" % fnv(pre.encode()) != m.group(4):
                    fail.append("line %d: [BF] %s fails its check" % (n, m.group(1))); continue
                if int(m.group(1)) != nbf:
                    fail.append("line %d: [BF] %s where %d was due" % (n, m.group(1), nbf)); continue
                nbf += 1
                continue
            if l.startswith("[CK] ") or l.startswith("[CH] "):
                fail.append("line %d: a %s line %s" % (n, l[:4], "not owed by the status line before it (each status line is followed by exactly its three [CK] lines, and [CH] only after t=200's)" if kboot else "in a boot that is not a K image (%s)" % b["name"])); continue
            if l.startswith("FATAL cores-") or l.startswith("[R0542 KS]"):
                if not cores:
                    fail.append("line %d: a cores FATAL in a boot without smp-cores=on" % n); continue
                ms = re.match(FATAL_STALL, l)
                if ms:
                    if (ms.group(1) == "lock") != (ms.group(4) is not None):
                        fail.append("line %d: lock= and holder= present iff wait=lock: %r" % (n, l[:120])); continue
                    if ms.group(1) == "drain-switch" and ms.group(3) != "switch" or ms.group(3) == "switch" and ms.group(1) != "drain-switch":
                        fail.append("line %d: site=switch goes with wait=drain-switch and only with it (ADR-0081 D7.4)" % n); continue
                    el = int(ms.group(2))
                    notes.append("line %d: FATAL cores-stall wait=%s site=%s, elapsed %d ticks = %.0f cycles = %.3f ms - a stop (R-Q3-RETURN)"
                                 % (n, ms.group(1), ms.group(3), el, el * 27.91, el / 54000.0))
                    ended = n; continue
                if re.match(FATAL_CLASS, l) or re.match(START_FAIL, l):
                    notes.append("line %d: %s - an instrument stop, not R-Q3-RETURN" % (n, l)); ended = n; continue
                fail.append("line %d: a cores FATAL line not in the grammar: %r" % (n, l[:140]))
        if expect:
            notes.append("%s: the capture ends inside the [CK] block of t=%d (%d line(s) of it not printed: the power-off at the stop time)" % (b["name"], expect[0][1], len(expect)))
        summary.append("%s: %s%s, %d status line(s)%s%s%s" % (b["name"], "cores " if cores else "OFF", ("kind=" + kind) if printing else ("image C" if cores else ""),
                       nst, (", %d [BF] line(s) in order" % nbf) if hashb else "", (", %d [CK]/[CH] line(s) in order, [CH] %s" % (nck, "present" if ch_seen else "absent")) if kboot else "",
                       "; ends at its stop line" if ended else ""))
    if not boots:
        fail.append("no banner line")
    if not quiet:
        for f in fail[:20]:
            print("  [FAIL] " + f)
        for x in pnotes:
            print("  [NOTE] " + x)
        if tail:
            print("  [NOTE] cut tail (power-off), not compared: %d bytes, first characters '%s'" % (len(tail.encode("utf-8", errors="replace")), "".join(c if c.isprintable() else "?" for c in tail[:40])))
        for x in notes:
            print("  [NOTE] " + x)
        if not fail:
            print("  [PASS] cores grammar: " + "; ".join(summary))
    return fail


def selftest():
    bad = 0
    # the token table against the expressions
    blk = "".join(TOKENS[0:1]) + "".join(t + "7" for t in TOKENS[3:12])
    ok = re.search(CORES, "[R0449 KS] t=5s" + blk) and re.search(CORES, "x" + TOKENS[1] + "".join(t + "7" for t in TOKENS[3:12])) and re.search(CORES, "x" + TOKENS[2] + "".join(t + "7" for t in TOKENS[3:12]))
    for w in LIVE_WAITS.split("|"):   # [R0555: the live waits; wrap retired - its token stays in the table (am_cores_wait_name still names it)]
        for site in ("step", "status", "switch"):
            if site == "switch" and w != "drain-switch":
                continue
            line = TOKENS[12] + w + "".join(t + "3" for t in TOKENS[13:20]) + TOKENS[20] + site + (TOKENS[24] + "1" + TOKENS[25] + "2" if w == "lock" else "")
            ok = ok and re.match(FATAL_STALL, line)
    ok = ok and re.match(START_FAIL, TOKENS[27].rstrip("\n"))
    print("  [%s] selftest: the token table builds lines the expressions accept (the cores: block of kinds h, w, k; every wait name and site of the FATAL line; the start-failure line)" % ("PASS" if ok else "FAIL"))
    bad += 0 if ok else 1
    # every string literal board_cores.c prints is in the table
    src = open(os.path.join(ROOT, "src/hal/rpi4/board_cores.c"), encoding="utf-8").read()
    src = re.sub(r"/\*.*?\*/|//[^\n]*", " ", src, flags=re.S)
    lits = set()
    for m in re.finditer(r"\b(?:uart0_puts|bk_puts)\s*\(", src):   # every literal inside a uart0_puts or (K, part B) bk_puts argument, ternaries included
        i, depth = m.end(), 1
        while i < len(src) and depth:
            depth += {"(": 1, ")": -1}.get(src[i], 0); i += 1
        lits |= set(bytes(x, "utf-8").decode("unicode_escape") for x in re.findall(r'"((?:\\.|[^"\\])*)"', src[m.end():i - 1]))
    missing = sorted(x for x in lits if x not in TOKENS)
    print("  [%s] selftest: the %d string literals board_cores.c prints are all in the token table%s" % ("PASS" if not missing else "FAIL", len(lits), (": missing %s" % missing) if missing else ""))
    bad += 1 if missing else 0
    # [R0558 / ADR-0085 A3 S1: the S1 image's optional tokens parse, in their places; the same line without them still parses; a token out of place does not]
    def _ckp(body):
        x = "[CK] 5 P n=109 lines=34008 cyc=2720640000 ticks=97165714 tmed=95232 tp95=96256 tmax=99000%s ev=1/2/3/4/5/6 fq=0/0 ww=0/0 mw=0/0 sw=1/12%s lag=0/0 wk=1 ee=0" % body
        return re.match(CKC, x + " %016x" % fnv(x.encode())) is not None
    ok_p = _ckp((" tmaxf=1234 nb=4@96450", " pw=109/2900/109")) and _ckp(("", "")) and not _ckp((" nb=4@96450 tmaxf=1234", "")) and not _ckp(("", " pw=1/2"))
    print("  [%s] selftest: the S1 tokens ` tmaxf=F nb=N@E` after tmax and ` pw=N/T/I` after sw parse; absent they parse as before; out of order or short they do not" % ("PASS" if ok_p else "FAIL"))
    bad += 0 if ok_p else 1
    # synthetic captures
    def bf(n, h, ln):
        t = "[BF] %d %016x %d" % (n, h, ln)
        return t + " %016x" % fnv(t.encode())
    def st(t, kind, c, extra=""):
        return ("[R0449 KS] t=%ds frame=%d pc=$00FC0000 ratio=100 max_step_cck=1 smp=3/3 wk=1/2/3 fifo_empty_drains=0 audio_out=1%s cores: kind=%s fqw=%d ww=%d wws=%d mw=%d fqt=%d wwt=%d mwt=%d pend=0 stkhw=272"
                % (t, t * 50, extra, kind, c[0], c[1], c[2], c[3], c[4], c[5], c[6]))
    def boot(name, cfg, body):
        return ["=== Aminds IMAGE: %s [layout=default kickstart=yes music=on stages=off smp=on%s disk=x.adf%s] ===" % (name, cfg, "" if "board-hash" in cfg else ""),
                "[BOOT] 4 MMU and caches ENABLED", "[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=1/2/3", "[BOOT] 5 C environment live"] + body
    H = " smp-cores=on board-hash=on id=x"
    W = " smp-cores=on cores-fw=on board-hash=on id=x"
    def hb(kind, c2=(1, 20, 18, 5, 9, 30, 7), mid=None):
        return [bf(0, 0x1234, 312), st(5, kind, (0, 10, 9, 2, 0, 15, 3)), bf(1, 0x5678, 313), mid or st(10, kind, c2), bf(2, 0x9abc, 312)]
    cases = [
        ("identity H", boot("r0542-bench-h", H, hb("h")), True),
        ("identity W", boot("r0542-bench-w", W, hb("w", (40, 20, 19, 5, 900, 30, 7))), True),
        ("a capture ending at a FATAL", boot("r0542-bench-h", H, hb("h")[:3] + ["FATAL cores-stall wait=fq awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5400001 site=step"]), True),
        ("a changed digit under a [BF] check", boot("r0542-bench-h", H, hb("h")[:2] + [bf(1, 0x5678, 313)[:-1] + "0" if not bf(1, 0x5678, 313).endswith("0") else bf(1, 0x5678, 313)[:-1] + "1"]), False),
        ("a gap in [BF] n", boot("r0542-bench-h", H, [bf(0, 1, 312), bf(2, 3, 312)]), False),
        ("site=switch with the line missing wait=drain-switch's fields", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=drain-switch awaited=9 site=switch"]), False),
        ("wait=wrap, retired (R0555, ADR-0085 D9.1)", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=wrap awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5 site=step"]), False),
        ("site=switch with wait=fq", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=fq awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5 site=switch"]), False),
        ("a cores: block in image C", boot("r0542-bench-c", " smp-cores=on", [st(5, "h", (0, 1, 1, 0, 0, 0, 0))]), False),
        ("kind disagreeing with the banner", boot("r0542-bench-w", W, hb("h")), False),
        # 8 (R0542 A1, ADR-0081 Amendment A1 D21.2): the working-depth token
        ("A1: identity W with cores-depth=32 (the new W image)", boot("r0542-bench-w", W.replace(" cores-fw=on", " cores-fw=on cores-depth=32"), hb("w", (40, 20, 19, 5, 900, 30, 7))), True),
        ("A1: cores-depth=32 in an H banner", boot("r0542-bench-h", H.replace(" smp-cores=on", " smp-cores=on cores-depth=32"), hb("h")), False),
        ("A1: cores-depth=64 in a W banner", boot("r0542-bench-w", W.replace(" cores-fw=on", " cores-fw=on cores-depth=64"), hb("w", (40, 20, 19, 5, 900, 30, 7))), False),
        ("A1: cores-depth=32 in an OFF hash banner", ["=== Aminds IMAGE: r0522-hash [layout=default kickstart=yes music=on stages=off cores-depth=32 disk=x.adf board-hash=on id=x] ==="], False),
        ("a cores: field in an OFF boot", ["=== Aminds IMAGE: r0522-hash [layout=default kickstart=yes music=on stages=off disk=x.adf board-hash=on id=x] ===",
                                           st(5, "h", (0, 1, 1, 0, 0, 0, 0)).replace(" smp=3/3 wk=1/2/3", "")], False),
        ("lock= with wait=fq", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=fq awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5 site=step lock=1 holder=2"]), False),
        ("fqw decreasing", boot("r0542-bench-w", W, hb("w", (0, 20, 19, 5, 9, 30, 7)) [:1] + [st(5, "w", (5, 10, 9, 2, 0, 15, 3)), st(10, "w", (4, 20, 19, 5, 9, 30, 7))]), False),
        ("wws decreasing", boot("r0542-bench-w", W, [st(5, "w", (5, 10, 9, 2, 0, 15, 3)), st(10, "w", (6, 20, 8, 5, 9, 30, 7))]), False),
        ("a cores: field not at the line's tail", boot("r0542-bench-h", H, hb("h", mid=st(10, "h", (1, 20, 18, 5, 9, 30, 7)) + " bh_drops=0")), False),
        ("site= missing", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=fq awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5"]), False),
        ("a [BF] line in an image that is not a cores hash image", boot("r0542-bench-c", " smp-cores=on", [bf(0, 1, 312)]), False),
    ]
    # 1b (part B, the t=60 status line): ks_on_status's D8 block ends with its own newline, so the block lands on a line of its own
    D8 = ["[R0454 KS] D8 [prime, run end]: path=dma dma_hold_episodes=120", "        fifo_empty_seen=0 fifo_full_seen=0",
          "        final_fill=2224 (whole queue at run end; target 2304)", "[R0454 KS] audio delivery: DMA self-test pacing=PASS"]
    t60 = st(60, "h", (1, 21, 19, 5, 9, 31, 7))
    k60 = t60.find(" cores:")
    cases += [
        ("the t=60 status line with ks_on_status's D8 block, its cores: block on the line after (rejoined)",
         boot("r0542-bench-h", H, hb("h") + [t60[:k60]] + D8 + [t60[k60:], bf(3, 0x77, 312)]), True),
        ("a lone cores: block not after a D8 block", boot("r0542-bench-h", H, hb("h") + [t60[:k60], bf(3, 0x77, 312), t60[k60:]]), False),
        ("a lone cores: block after a D8 block whose status line already has one", boot("r0542-bench-h", H, hb("h") + [t60] + D8 + [t60[k60:]]), False),
        ("the t=60 status line with its D8 block and no cores: block at all", boot("r0542-bench-h", H, hb("h") + [t60[:k60]] + D8 + [bf(3, 0x77, 312)]), False),
    ]
    # 7 (part B): the K image's [CK] and [CH] lines
    K = " smp-cores=on cores-k=on"
    def chk(x):
        return x + " %016x" % fnv(x.encode())
    def ckc(tt, c, n=109):
        return chk("[CK] %d %s n=%d lines=%d cyc=%d ticks=%d tmed=79872 tp95=82944 tmax=84001 ev=1/2/3/4/5/6 fq=0/0 ww=%d/9 mw=1/2 %slag=40/3 wk=%d ee=0"
                   % (tt, c, n, n * 312, n * 312 * 80000, n * 312 * 80000 // 28, n, "sw=7/1234 " if c == "P" else "", n if c == "P" else 0))   # [R0555: sw= (D8.1) on the P lines; the S lines without it, as a pre-R0555 capture]
    def ck1(tt, snap="ok", k1="ok", torn_nums=False):
        if snap == "torn":
            return chk("[CK] %d 1 rp=%s bt=0 bc=- ev=-/-/-/-/-/- worst=0/0 k1=%s pm=0x7FFF0F3F snap=torn" % (tt, "5" if torn_nums else "0", k1))
        bc, ev = ("123456", "1/2/3/4/5/6") if k1 == "ok" else ("-", "-/-/-/-/-/-")
        return chk("[CK] %d 1 rp=34000 bt=50000000 bc=%s ev=%s worst=2100/2087 k1=%s pm=0x7FFF0F3F snap=%s" % (tt, bc, ev, k1, snap))
    def chline(pairs, n=None):
        return chk("[CH] 200 P n=%d bins=%d%s" % (sum(c for _, c in pairs) if n is None else n, len(pairs), "".join(" %d:%d" % pc for pc in pairs)))
    def kst(tt, c, extra=""):
        return st(tt, "k", c, extra)
    def kwin(tt, c, snap="ok", k1="ok", torn_nums=False, ch=None):
        return [kst(tt, c), ckc(tt, "P"), ckc(tt, "S"), ck1(tt, snap, k1, torn_nums)] + ([ch] if ch else [])
    CH0 = chline([(78848, 100), (79872, 300), (80896, 36)])
    def kb(**kw):
        return (kwin(195, (0, 10, 9, 2, 0, 15, 3)) + kwin(200, (0, 20, 18, 4, 0, 30, 6), ch=CH0) + kwin(205, (0, 30, 27, 6, 0, 45, 9)))
    k60 = kst(60, (0, 5, 4, 1, 0, 7, 1))
    j60 = k60.find(" cores:")
    cases += [
        ("identity K (t=195, 200 with [CH], 205)", boot("r0542-bench-k", K, kb()), True),
        ("K: the t=60 status line, its D8 block, its cores: block alone, then its [CK] lines",
         boot("r0542-bench-k", K, [k60[:j60]] + D8 + [k60[j60:], ckc(60, "P"), ckc(60, "S"), ck1(60)] + kb()), True),
        ("K: a snap=torn line printing no number it did not read", boot("r0542-bench-k", K, kwin(195, (0, 1, 1, 0, 0, 0, 0), snap="torn")), True),
        ("K: a void probe (bc and ev '-')", boot("r0542-bench-k", K, kwin(195, (0, 1, 1, 0, 0, 0, 0), k1="void")), True),
        ("K: the capture ends inside t=205's [CK] block (the power-off)", boot("r0542-bench-k", K, kb()[:-2]), True),
        ("K: a missing [CK] ... 1 line", boot("r0542-bench-k", K, kb()[:3] + kb()[4:]), False),
        ("K: a [CH] line at t=195", boot("r0542-bench-k", K, kwin(195, (0, 1, 1, 0, 0, 0, 0), ch=CH0)), False),
        ("K: a changed digit under a [CK] check", boot("r0542-bench-k", K, kb()[:1] + [kb()[1][:-1] + ("0" if not kb()[1].endswith("0") else "1")] + kb()[2:]), False),
        ("K: a [CK] line with another t", boot("r0542-bench-k", K, [kst(195, (0, 1, 1, 0, 0, 0, 0)), ckc(190, "P"), ckc(195, "S"), ck1(195)]), False),
        ("K: the S line before the P line", boot("r0542-bench-k", K, [kst(195, (0, 1, 1, 0, 0, 0, 0)), ckc(195, "S"), ckc(195, "P"), ck1(195)]), False),
        ("K: a snap=torn line printing a number", boot("r0542-bench-k", K, kwin(195, (0, 1, 1, 0, 0, 0, 0), snap="torn", torn_nums=True)), False),
        ("K: bc '-' with k1=ok", boot("r0542-bench-k", K, [kst(195, (0, 1, 1, 0, 0, 0, 0)), ckc(195, "P"), ckc(195, "S"),
                                                           chk("[CK] 195 1 rp=1 bt=1 bc=- ev=1/2/3/4/5/6 worst=50/50 k1=ok pm=0x7FFF0F3F snap=ok")]), False),
        ("K: a [CH] whose counts do not sum to n", boot("r0542-bench-k", K, kwin(195, (0, 1, 1, 0, 0, 0, 0)) + kwin(200, (0, 2, 2, 0, 0, 0, 0), ch=chline([(79872, 3)], n=4))), False),
        ("K: a damaged [CH] check", boot("r0542-bench-k", K, kwin(195, (0, 1, 1, 0, 0, 0, 0)) + kwin(200, (0, 2, 2, 0, 0, 0, 0), ch=CH0[:-1] + ("0" if not CH0.endswith("0") else "1"))), False),
        ("K: a second [CH] (a later t=200 after a rewind)", boot("r0542-bench-k", K, kb()[:8] + kwin(200, (0, 21, 19, 4, 0, 31, 6), ch=CH0)), False),
        ("K: a [CK] line in an H boot", boot("r0542-bench-h", H, hb("h")[:2] + [ckc(5, "P")]), False),
        ("K: kind=h in a K boot", boot("r0542-bench-k", K, [st(195, "h", (0, 1, 1, 0, 0, 0, 0)), ckc(195, "P"), ckc(195, "S"), ck1(195)]), False),
        ("K: a FATAL cores-class refused line ends the capture", boot("r0542-bench-k", K, kb()[:4] + ["FATAL cores-class refused class=S field=4097"]), True),
    ]
    good = boot("r0542-bench-h", H, hb("h"))
    midcut = list(good); midcut[-3] = bf(1, 0x5678, 313)[:14]
    cases += [   # (name, capture lines, want, final piece): the ruling's cases; the final piece is written after the lines' newline
        ("an unterminated cut [BF] tail (the ruling)", good, True, "[BF] 3 00ab"),
        ("an unterminated cut status-line tail (the ruling)", good, True, "[R0449 KS] t=15s frame=750 pc=$00FC0000 smp=3/3 wk=1/2/3 fifo_empty"),
        ("the same cut tail with its newline", good, False, "[BF] 3 00ab\n"),
        ("a cut line in the middle (terminated)", midcut, False, ""),
        ("a cut line in the middle and an unterminated tail", midcut, False, "[BF] 3 00ab"),
        ("a cut line before the unterminated tail (only the final line is set aside)", good + [bf(3, 0x1, 312)[:14]], False, "[BF] 4 00ab"),
        ("an unterminated tail that is a complete valid line (nothing to cut)", good, True, bf(3, 0x1, 312)),
    ]
    d = tempfile.mkdtemp(prefix="r0542_gram_st.")
    try:
        for case in cases:
            name, cap, want = case[:3]
            p = os.path.join(d, "c.log")
            open(p, "w").write("\n".join(cap) + "\n" + (case[3] if len(case) > 3 else ""))
            f = check(p, quiet=True)
            ok = (not f) == want
            print("  [%s] selftest: %s %s%s" % ("PASS" if ok else "FAIL", name, "passes" if want else "fails", "" if ok else (" - got: %s" % (f[:2] if f else "a pass"))))
            bad += 0 if ok else 1
        PCH = "\n".join(PC_HDR[:2] + ["port is        : /dev/ttyUSB0"] + PC_HDR[3:]) + "\n"
        PCT = "\nTerminating...\nSkipping tty reset...\nThanks for using picocom\n"   # picocom's closing block with the newline it prints before it
        pcut = "[BF] 3 00ab"
        pcases = [   # D1 (Francesco, 2026-10-12): (name, header, lines, tail+trailer, want pass, header removed, trailer removed)
            ("D1: a picocom capture with a cut tail", PCH, good, pcut + PCT, True, True, True),
            ("D1: a picocom capture whose last board line is terminated", PCH, good, PCT, True, True, True),
            ("D1: a board-made line after the cut (not picocom's text) stays a failure", PCH, good, pcut + "\nFOO\n" + PCT, False, True, True),
            ("D1: a closing line that is not exactly picocom's is not removed", PCH, good, pcut + PCT.replace("picocom\n", "picocom2\n"), False, True, False),
            ("D1: a closing block whose middle line is not exactly picocom's is not removed", PCH, good, pcut + PCT.replace("reset...\n", "reset..!\n"), False, True, False),
            ("D1: a header line that is not exactly picocom's is not removed", PCH.replace("115200", "9600"), good, pcut + PCT, True, False, True),
            ("D1: picocom's blocks in the middle are board lines", "", good[:2] + (PCH + PCT.lstrip("\n")).split("\n") + good[2:], "", True, False, False),
        ]
        for name, hdr, cap, rest, want, wh, wt in pcases:
            p = os.path.join(d, "c.log")
            open(p, "w").write(hdr + "\n".join(cap) + "\n" + rest)
            f = check(p, quiet=True)
            gh, gt = any(x.startswith("picocom header") for x in PICO_NOTES), any(x.startswith("picocom trailer") for x in PICO_NOTES)
            ok = (not f) == want and gh == wh and gt == wt
            print("  [%s] selftest: %s %s%s%s" % ("PASS" if ok else "FAIL", name, "passes" if want else "fails", ("; header removed" if gh else "") + ("; trailer removed" if gt else ""),
                  "" if ok else (" - got: %s" % (f[:2] if f else "a pass"))))
            bad += 0 if ok else 1
    finally:
        subprocess.run(["rm", "-rf", d])
    print("selftest: %s" % ("every case as declared" if not bad else "%d case(s) not as declared" % bad))
    return bad


if ARG == "--selftest":
    print("=== R0542 check_cores_log_grammar.sh --selftest (ADR-0081 D7; SPEC 5.4; the H, W and K parts) ===")
    sys.exit(1 if selftest() else 0)
print("=== R0542 check_cores_log_grammar.sh: %s ===" % ARG)
sys.exit(1 if check(ARG) else 0)
PYEOF
