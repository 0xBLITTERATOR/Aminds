#!/usr/bin/env python3
# check_hu_cap.py - R0577 Gate 3, T-HU-CAP (specs/usb_default_switch.md revision 2b, DS-8.6, DS-5.10 (E); ADR-0070 D6 and T6; RATIFIED by Francesco 2026-12-01):
# THE CAPTURE PARSER DOES NOT TRIP ON THE USB LINES. tools/board_compare.sh is NOT edited (DS-8.6: "the tool is not edited if its selftest already passes with the lines"); this
# test runs the REAL tool, through the sitting's own command tools/board_compare_exit.sh, on synthetic H+U captures and requires the verdicts below.
#
# THE CAPTURE'S BODY IS THE BOARD'S OWN GRAMMAR: the [BI] and [BH] lines are those T-WIRE-H's wire build writes (test_wire_h.c: kbd_input.c's record sink with the shared formatter
# am_inrec_format, and src/hal/rpi4/board_hash.c's bh_append / bh_barrier / bh_barriers_done / bh_drain, with their checks, digests and folds), not lines typed here. Around them,
# the H+U boot's other lines in the printers' forms: the banner of DS-5.1 (board-hash=on id=..., smp-cores=on, the four usb- tokens, ext-drives=on), the Kickstart line, the [XD]
# line of boot 2 (external=1, a500_pal_df1), the two [BM] lines, [BF] k before [BH] k (the board's order, R0572's c2b), [USBH] lines and H+U status lines (" vs: off usb: ...").
# THE HOST IS A STAND-IN (this file run as `host`, the exporter's command line): it applies each script event at its key (the E lines), and its barrier folds and frame hashes are
# computed from the same barrier hashes test_wire_h.c's harness hands board_hash.c (bar_hash(f) = f * 0x9E3779B97F4A7C15 + 0x1234, one barrier a field) and from a per-field
# frame-hash rule; `oracle fnv` is the REAL oracle (the second argument), so every [BH] check, span digest and [BM]/[BF] word is read by the project's own FNV, never by this file.
# What is under test is therefore the tool's capture side (steps 1-3, the E-line check of step 4, steps 5-6, the cut-tail rule), exactly DS-5.10's subject; the replay of a
# real machine is R0522's test_board_method (T3, T4, T6), re-run unchanged by the verify.
#
# THE CASES (each verdict decided here, from this file's own construction):
#   plain      the capture without any USB line                           PASS over N fields, BF: N lines equal, 2 not compared; EXIT 0
#   usb        [USBH] ring records, [USBH] boot lines and H+U status lines between [BI] lines, between a span's last [BI] and its [BH], and between [BF] and [BH]
#                                                                          the SAME output as plain, byte for byte; EXIT 0
#   usbcut     a [BI] line of field j's span cut by a direct [USBH] print (the line's tail on the next line)     DAMAGED at field j (the lines vouched by [BH] j), PASS over j fields; EXIT 3
#   statcut    a [BH] line cut by a status line                            DAMAGED at field j ([BH] line j fails its check), PASS over j fields; EXIT 3
#   tail       the plain capture with a [USBH] record cut by the power-off as the last line (no line end)       PASS over N fields and the note "cut tail (power-off)"; EXIT 0
# Usage: python3 -I -B check_hu_cap.py <r0577_test_wire_h> <oracle>      (HU_TOOLS: the tools directory, default this tree's; for the mutant runs)
#        check_hu_cap.py host ...   (the stand-in exporter; called by the tool)
import hashlib, os, re, shutil, subprocess, sys, tempfile

ID = "r0577hucapselftest"
INIT = 0xcbf29ce484222325
MASK = 0xFFFFFFFFFFFFFFFF


def fnv(h, b):
    for x in b:
        h ^= x
        h = (h * 0x100000001b3) & MASK
    return h


def bar_hash(f):
    return (f * 0x9E3779B97F4A7C15 + 0x1234) & MASK


def frame_hash(k):
    return fnv(INIT, b"r0577 hu-cap frame %d" % k)


def frame_lines(k):
    return 312 + (k % 2)


# ------------------------------------------------------------------ the stand-in exporter
def host(argv):
    if "--version" in argv:
        print("refexport id=%s" % ID)
        return 0
    a = {}
    i = 0
    while i < len(argv):
        if argv[i].startswith("--") and i + 1 < len(argv):
            a.setdefault(argv[i], []).append(argv[i + 1])
            i += 2
        else:
            i += 1
    nf = int(a["--fields"][0])
    script = open(a["--script"][0], encoding="ascii").read().split("\n")
    with open(a["--out"][0], "w") as m:
        m.write("# aminds refexport v1 (R0577 T-HU-CAP stand-in)\ncolumns F field frame_hash audio_hash samples lines same_as_previous\n")
        for s in script:
            if not s:
                continue
            key, ev = s.split(" ", 1)
            f, l = key.split(":")
            m.write("E %s %s %s\n" % (f, l, ev))
        for k in range(nf):
            m.write("F %d %016x %016x 0 %d 0\n" % (k, frame_hash(k), INIT, frame_lines(k)))
    with open(a["--barriers"][0], "w") as b:      # the stand-in oracle prints this file for `barriers --fold-fields`: index frame serial barriers fold
        for k in range(nf):
            fr = k + 1
            b.write("%d %d %d 1 %016x\n" % (k, fr, fr * 313, fnv(INIT, bar_hash(fr).to_bytes(8, "little"))))
    return 0


# ------------------------------------------------------------------ the captures
USBH = ["[USBH] > B1 rd status", "[USBH] dev slot=3 vid=0x0079 pid=0x0006 cls=0/0/0 port=4 speed=1", "[USBH] epst slot=3 dci=3 cc=1 len=8",
        "[USBH] hid slot=2 if=1 kind=named", "[USBH] boot start=1 t_us=1532"]
STATUS = ("[R0449 KS] t=%ds frame=%d pc=$00FC0F94 ratio=97 max_step_cck=95 smp=3/3 wk=156200/2/1 fifo_empty_drains=0 max_drain_gap_us=141 vs: off usb: st=run dev=3 hub=1 ev=678 "
          "cmd=14 err=0 kb: rep=0 kbwr=3450 wr=3520 rd=3520 pt: rep=0 floor=682 stat=5 pd: rep=609 chg=0 px: walk=2 aw: fields=199 lead_min_us=-189886 tx_stalls=3583 "
          "tx_max_fill=4096 bh_waits=0 bh_max=0 bh_drops=0")


def header(rom_sha16, bm0, bm1):
    return ["=== Aminds IMAGE: r0577-h [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on "
            "ext-drives=on disk=Wb13_Shell_R0573.adf board-hash=on id=%s] ===" % ID,
            "=== Aminds R0449 - Kickstart 1.3 cold start === ROM 262144 bytes, sha256 %s... (checked at configure time), reset PC=$00FC00D2" % rom_sha16,
            "[XD] drives.txt: external=1 profile=a500_pal_df1",
            "[BM] medium_id=%s insert_us=3901" % bm0,
            "[BM] df1 medium_id=%s insert_us=4012" % bm1]


def bf_line(k):
    t = "[BF] %d %016x %d" % (k, frame_hash(k), frame_lines(k))
    return t + " %016x" % fnv(INIT, t.encode())


def body(wire_lines, usb):
    """the wire capture's [BI]/[BH] lines (labels dropped), [BF] k before [BH] k, two [BF] after the last [BH]; with usb, the USB host's lines interleaved"""
    out, k, n = [], 0, 0
    for ln in wire_lines:
        if ln.startswith("# scenario"):
            continue
        if ln.startswith("[BH] "):
            out.append(bf_line(k))
            if usb and k % 3 == 0:
                out.append(USBH[k % len(USBH)])              # between [BF] k and [BH] k
            k += 1
        elif usb and ln.startswith("[BI] "):
            n += 1
            if n % 37 == 0:
                out.append(USBH[n % len(USBH)])
            if n % 211 == 0:
                out.append(STATUS % (5 * (n // 211), 250 * (n // 211)))
        out.append(ln)
        if usb and ln.startswith("[BI] ") and n % 53 == 0:
            out.append(USBH[(n + 1) % len(USBH)])            # right after a [BI] line (before the next [BI] or the [BH])
    out.append(bf_line(k))
    out.append(bf_line(k + 1))
    return out, k


def write(path, lines, tail=""):
    with open(path, "wb") as f:
        f.write(("\r\n".join(lines) + "\r\n" + tail).encode("ascii"))


def run_tool(tools, cap, rom, adf0, adf1, env):
    r = subprocess.run(["bash", os.path.join(tools, "board_compare_exit.sh"), cap, rom, adf0, adf1], capture_output=True, text=True, env=env)
    return r.returncode, r.stdout


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == "host":
        return host(sys.argv[2:])
    if len(sys.argv) != 3:
        print("usage: check_hu_cap.py <r0577_test_wire_h> <oracle>")
        return 2
    wire_exe, oracle = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.realpath(os.path.join(here, "../../../.."))
    tools = os.path.abspath(os.environ.get("HU_TOOLS", os.path.join(root, "tools")))
    d = tempfile.mkdtemp(prefix="r0577_hucap.")
    try:
        if os.path.realpath(d).startswith(root + os.sep):
            print("[FAIL] the scratch directory is inside the work tree")
            return 2
        # the stand-ins: the exporter (this file) and the oracle (the real one for fnv; the stand-in's fold file for barriers)
        rx = os.path.join(d, "refexport_standin")
        with open(rx, "w") as f:
            f.write("#!/usr/bin/env bash\nexec python3 -I -B %s host \"$@\"\n" % os.path.abspath(__file__))
        orx = os.path.join(d, "oracle_standin")
        with open(orx, "w") as f:
            f.write("#!/usr/bin/env bash\nif [ \"$1\" = barriers ]; then cat \"$3\"; else exec %s \"$@\"; fi\n" % oracle)
        os.chmod(rx, 0o755)
        os.chmod(orx, 0o755)
        # the stand-in ROM and diskettes (their words are read by the real oracle and sha256, as the tool reads them)
        rom, adf0, adf1 = os.path.join(d, "ks.rom"), os.path.join(d, "df0.adf"), os.path.join(d, "df1.adf")
        open(rom, "wb").write(bytes((i * 7 + 3) & 0xFF for i in range(262144)))
        open(adf0, "wb").write(bytes((i * 13 + 1) & 0xFF for i in range(901120)))
        open(adf1, "wb").write(bytes((i * 17 + 5) & 0xFF for i in range(901120)))
        rom_sha16 = hashlib.sha256(open(rom, "rb").read()).hexdigest()[:16]
        bm = []
        for a in (adf0, adf1):
            r = subprocess.run([oracle, "fnv", a], capture_output=True, text=True)
            if r.returncode != 0 or not re.fullmatch(r"[0-9a-f]{16}", r.stdout.strip()):
                print("[FAIL] the oracle's fnv could not be read on %s (%s)" % (a, r.stdout.strip()))
                return 2
            bm.append(r.stdout.strip())
        # the body: the wire build's own capture
        wcap = os.path.join(d, "wire.cap")
        r = subprocess.run([wire_exe, wcap], capture_output=True, text=True)
        if r.returncode != 0:
            print(r.stdout)
            print("[FAIL] T-HU-CAP: the wire build of test_wire_h.c failed (exit %d)" % r.returncode)
            return 1
        wl = open(wcap, "rb").read().decode("ascii").replace("\r", "").split("\n")
        if wl and wl[-1] == "":
            wl.pop()
        hdr = header(rom_sha16, bm[0], bm[1])
        boot = ["[USBH] boot start=1 t_us=1532", "[USBH] > B1 rd swinit"]
        plain, nbh = body(wl, False)
        usb, nbh2 = body(wl, True)
        n = nbh
        nscript = 0
        seen = 0
        for ln in wl:                                         # the script: the [BI] lines before [BH] n-1 (counted here from the construction)
            if ln.startswith("[BH] "):
                seen += 1
                if seen == n:
                    break
            elif ln.startswith("[BI] "):
                nscript += 1
        caps = {}
        write(os.path.join(d, "plain.cap"), hdr + plain); caps["plain"] = os.path.join(d, "plain.cap")
        write(os.path.join(d, "usb.cap"), hdr + boot + usb); caps["usb"] = os.path.join(d, "usb.cap")
        # usbcut: a [BI] line of [BH] j's span (the lines after [BH] j-1, vouched by [BH] j) cut by a direct print of a [USBH] record; j the first span from n/2 that holds one
        spans, k = {}, 0
        for ln in plain:
            if ln.startswith("[BH] "):
                k += 1
            elif ln.startswith("[BI] ") and len(ln) > 20:
                spans.setdefault(k, ln)
        jcut = min(x for x in spans if n // 2 <= x < n)
        cut, k, done = [], 0, False
        for ln in plain:
            if ln.startswith("[BH] "):
                k += 1
            if not done and k == jcut and ln == spans[jcut]:
                cut.append(ln[:16] + USBH[0])                 # the record's whole line lands inside the [BI] line ...
                cut.append(ln[16:])                           # ... whose tail follows on the next line
                done = True
                continue
            cut.append(ln)
        write(os.path.join(d, "usbcut.cap"), hdr + cut); caps["usbcut"] = os.path.join(d, "usbcut.cap")
        # statcut: [BH] j2 cut by a status line
        j2 = n // 3
        sc, k = [], 0
        for ln in plain:
            if ln.startswith("[BH] "):
                if k == j2:
                    sc.append(ln[:20] + (STATUS % (9, 450)))
                    sc.append(ln[20:])
                    k += 1
                    continue
                k += 1
            sc.append(ln)
        write(os.path.join(d, "statcut.cap"), hdr + sc); caps["statcut"] = os.path.join(d, "statcut.cap")
        write(os.path.join(d, "tail.cap"), hdr + plain, "[USBH] dev slot=3 vid=0x00"); caps["tail"] = os.path.join(d, "tail.cap")
        env = dict(os.environ)
        env.update({"REFEXPORT_NEW": rx, "REFEXPORT_XD": rx, "ORACLE": orx, "TMPDIR": d})
        env.pop("AMINDS_BOARD_COMPARE_ALLOW_DIRTY", None)
        res = {name: run_tool(tools, caps[name], rom, adf0, adf1, env) for name in ("plain", "usb", "usbcut", "statcut", "tail")}
        want_pass = "PASS over %d fields (script %d events, host %d fields)" % (n, nscript, n + 2)
        want_bf = "BF: %d lines equal, 2 not compared" % n
        fails = 0

        def row(name, ok, what):
            nonlocal fails
            rc, out = res[name]
            print("  [%s] T-HU-CAP %s: %s" % ("PASS" if ok else "FAIL", name, what))
            if not ok:
                fails += 1
                print("      got (exit %d):\n%s" % (rc, "\n".join("        " + x for x in out.splitlines())))
        rc, out = res["plain"]
        row("plain", rc == 0 and out.splitlines() == [want_bf, want_pass, "EXIT 0"], "'%s', '%s', EXIT 0 (%d [BH] lines from the board's board_hash.c)" % (want_bf, want_pass, n))
        rc, out = res["usb"]
        nu = sum(1 for x in usb if x.startswith("[USBH] ")) + len(boot)
        ns = sum(1 for x in usb if x.startswith("[R0449 KS] "))
        row("usb", rc == 0 and out == res["plain"][1], "%d [USBH] lines and %d status lines between the record's lines: the output is the plain capture's, byte for byte" % (nu, ns))
        rc, out = res["usbcut"]
        ol = out.splitlines()
        row("usbcut", rc == 3 and len(ol) >= 3 and ol[0].startswith("DAMAGED at field %d: the lines vouched by [BH] %d do not match" % (jcut, jcut))
            and any(x.startswith("PASS over %d fields" % jcut) for x in ol) and "FAIL" not in out and ol[-1] == "EXIT 3",
            "a [BI] line of field %d's span cut by a direct [USBH] print: DAMAGED at field %d, PASS over the %d fields before it, never FAIL; EXIT 3" % (jcut, jcut, jcut))
        rc, out = res["statcut"]
        row("statcut", rc == 3 and out.splitlines()[0].startswith("DAMAGED at field %d: [BH] line %d fails its check" % (j2, j2))
            and any(x.startswith("PASS over %d fields" % j2) for x in out.splitlines()) and "FAIL" not in out and out.splitlines()[-1] == "EXIT 3",
            "[BH] %d cut by a status line: DAMAGED at field %d, PASS over the %d fields before it, never FAIL; EXIT 3" % (j2, j2, j2))
        rc, out = res["tail"]
        row("tail", rc == 0 and out.splitlines() == ["cut tail (power-off), not compared: 26 bytes, first characters '[USBH] dev slot=3 vid=0x00'", want_bf, want_pass, "EXIT 0"],
            "a [USBH] record cut by the power-off as the last line: set aside (the cut-tail rule), the same PASS")
        print("[%s] T-HU-CAP (%d of 5 cases as declared)" % ("FAIL" if fails else "PASS", 5 - fails))
        return 1 if fails else 0
    finally:
        shutil.rmtree(d, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
