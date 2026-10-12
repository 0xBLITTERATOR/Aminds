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
FATAL_STALL = r"^FATAL cores-stall wait=(%s) awaited=%s replayed=%s pub=%s bus=%s paula=%s pending=%s elapsed=(%s) site=(step|status|switch)( lock=[012] holder=[12])?$" % ((WAITS,) + (N,) * 7)
FATAL_CLASS = r"^FATAL cores-class refused class=[PS] field=%s$" % N
START_FAIL = r"^\[R0542 KS\] \[FAIL\] am_machine_cores_start$"
BF = r"^\[BF\] (%s) ([0-9a-f]{16}) (%s) ([0-9a-f]{16})$" % (N, N)
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
# the token table: every literal the C prints for these lines (board_cores.c; guest.c's start-failure line), and the wait names
# am_cores_wait_name gives (am_cores.c). Checked against the expressions above by --selftest.
TOKENS = [" cores: kind=h", " cores: kind=w", " cores: kind=k", " fqw=", " ww=", " wws=", " mw=", " fqt=", " wwt=", " mwt=", " pend=", " stkhw=",
          "FATAL cores-stall wait=", " awaited=", " replayed=", " pub=", " bus=", " paula=", " pending=", " elapsed=", " site=",
          "step", "status", "switch", " lock=", " holder=", "\n", "[R0542 KS] [FAIL] am_machine_cores_start\n"]
WAIT_NAMES = WAITS.split("|")


def fnv(b):
    h = 0xcbf29ce484222325
    for x in b:
        h ^= x
        h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    return h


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


def check(path, quiet=False):
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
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
        prev, nst, nbf, ended = None, 0, 0, None
        for n, l in b["body"]:
            if ended is not None:
                fail.append("line %d: a line after the capture's stop line (line %d)" % (n, ended)); break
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
                fail.append("line %d: a %s line (the K image's grammar is R0542 Part B's)" % (n, l[:4])); continue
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
        summary.append("%s: %s%s, %d status line(s)%s%s" % (b["name"], "cores " if cores else "OFF", ("kind=" + kind) if printing else ("image C" if cores else ""),
                       nst, (", %d [BF] line(s) in order" % nbf) if hashb else "", "; ends at its stop line" if ended else ""))
    if not boots:
        fail.append("no banner line")
    if not quiet:
        for f in fail[:20]:
            print("  [FAIL] " + f)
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
    for w in WAIT_NAMES:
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
    for m in re.finditer(r"\buart0_puts\s*\(", src):   # every literal inside a uart0_puts argument, ternaries included
        i, depth = m.end(), 1
        while i < len(src) and depth:
            depth += {"(": 1, ")": -1}.get(src[i], 0); i += 1
        lits |= set(bytes(x, "utf-8").decode("unicode_escape") for x in re.findall(r'"((?:\\.|[^"\\])*)"', src[m.end():i - 1]))
    missing = sorted(x for x in lits if x not in TOKENS)
    print("  [%s] selftest: the %d string literals board_cores.c prints are all in the token table%s" % ("PASS" if not missing else "FAIL", len(lits), (": missing %s" % missing) if missing else ""))
    bad += 1 if missing else 0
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
        ("a capture ending at a FATAL", boot("r0542-bench-h", H, hb("h")[:3] + ["FATAL cores-stall wait=wrap awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5400001 site=step"]), True),
        ("a changed digit under a [BF] check", boot("r0542-bench-h", H, hb("h")[:2] + [bf(1, 0x5678, 313)[:-1] + "0" if not bf(1, 0x5678, 313).endswith("0") else bf(1, 0x5678, 313)[:-1] + "1"]), False),
        ("a gap in [BF] n", boot("r0542-bench-h", H, [bf(0, 1, 312), bf(2, 3, 312)]), False),
        ("site=switch with the line missing wait=drain-switch's fields", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=drain-switch awaited=9 site=switch"]), False),
        ("site=switch with wait=wrap", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=wrap awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5 site=switch"]), False),
        ("a cores: block in image C", boot("r0542-bench-c", " smp-cores=on", [st(5, "h", (0, 1, 1, 0, 0, 0, 0))]), False),
        ("kind disagreeing with the banner", boot("r0542-bench-w", W, hb("h")), False),
        ("a cores: field in an OFF boot", ["=== Aminds IMAGE: r0522-hash [layout=default kickstart=yes music=on stages=off disk=x.adf board-hash=on id=x] ===",
                                           st(5, "h", (0, 1, 1, 0, 0, 0, 0)).replace(" smp=3/3 wk=1/2/3", "")], False),
        ("lock= with wait=fq", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=fq awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5 site=step lock=1 holder=2"]), False),
        ("fqw decreasing", boot("r0542-bench-w", W, hb("w", (0, 20, 19, 5, 9, 30, 7)) [:1] + [st(5, "w", (5, 10, 9, 2, 0, 15, 3)), st(10, "w", (4, 20, 19, 5, 9, 30, 7))]), False),
        ("wws decreasing", boot("r0542-bench-w", W, [st(5, "w", (5, 10, 9, 2, 0, 15, 3)), st(10, "w", (6, 20, 8, 5, 9, 30, 7))]), False),
        ("a cores: field not at the line's tail", boot("r0542-bench-h", H, hb("h", mid=st(10, "h", (1, 20, 18, 5, 9, 30, 7)) + " bh_drops=0")), False),
        ("site= missing", boot("r0542-bench-h", H, hb("h")[:2] + ["FATAL cores-stall wait=wrap awaited=9 replayed=8 pub=9 bus=10 paula=9 pending=1 elapsed=5"]), False),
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
    finally:
        subprocess.run(["rm", "-rf", d])
    print("selftest: %s" % ("every case as declared" if not bad else "%d case(s) not as declared" % bad))
    return bad


if ARG == "--selftest":
    print("=== R0542 check_cores_log_grammar.sh --selftest (ADR-0081 D7; SPEC 5.4; the H and W parts) ===")
    sys.exit(1 if selftest() else 0)
print("=== R0542 check_cores_log_grammar.sh: %s ===" % ARG)
sys.exit(1 if check(ARG) else 0)
PYEOF
