#!/usr/bin/env python3
"""inject_probe_r0581.py - R0581 Gate 0, THE OWNER'S RULE 3 (2026-11-25) for the probe boot (releases/R0581_Full_Height/docs/gate0/probe_spec.txt 6):
every foreseen outcome of the sitting is INJECTED on the PC and the reader (tests/target/read_probe_r0581.py) must classify it as declared.
Model in force: Opus 5.5. Written before any capture of a probe image exists.

THE LOGS. The probe's lines are produced by the probe's OWN C file, tests/target/probe_src/fb_probe_r0581.c, compiled here UNCHANGED against a scripted
firmware (tests/host/probe_host_mock.c, one scenario a case). The lines before them are main.c's, as the board prints them (a real capture's head,
logs/r0580_s2_p.log on main: a blank line, the banner, the R0374 title, markers 1-2, 3 and 4), with the probe image's banner configuration read from
the built image (the configure of -DAMINDS_FB_PROBE=ON, no ROM: "layout=default kickstart=no music=on stages=off fb-probe=on smp=on disk=Wb13_1.adf").
Every line ends "\\r\\n" as the UART sends it (one case with "\\n" only). The log-level cases (nothing, noise, a stop before the probe, another image,
a corrupted line) are edits of those logs, each declared below.

Usage: python3 -I -B inject_probe_r0581.py [--reader PATH] [--quiet]      exit 0 iff every case reads as declared
"""
import os
import random
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
READER = os.path.join(HERE, "..", "target", "read_probe_r0581.py")
CFG = "layout=default kickstart=no music=on stages=off fb-probe=on smp=on disk=Wb13_1.adf"
CODES = {"FIVE": 0, "FOUR": 10, "FEWER": 11, "REFUSED": 12, "BAD-GRANT": 13, "GEOMETRY": 14, "FIVE-UNHONOURED": 15,
         "NO-OUTPUT": 20, "STOPPED-BEFORE": 21, "INCOMPLETE": 22, "WRONG-IMAGE": 23, "MALFORMED": 24}


def head(name, cfg=CFG, markers=("1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1",
                                 "3 building translation tables, enabling MMU + D-cache + I-cache",
                                 "4 MMU and caches ENABLED - this line came through the new mapping")):
    return ["", "", "=== Aminds IMAGE: %s [%s] ===" % (name, cfg), "=== Aminds R0374 - Target Configuration ==="] + ["[BOOT] " + m for m in markers]


def build(tmp):
    """the probe's C file against the PATCHED am_fb_rpi4.h (probe_r0581.patch's header hunk applied to a copy, as build_r0581_probe.sh applies the
    whole patch to a clone; src/ is never changed)"""
    exe = os.path.join(tmp, "probe_host")
    hal = os.path.join(tmp, "src", "hal", "rpi4")
    os.makedirs(hal)
    shutil.copy(os.path.join(REPO, "src", "hal", "rpi4", "am_fb_rpi4.h"), hal)
    subprocess.run(["git", "apply", "--include=src/hal/rpi4/am_fb_rpi4.h", os.path.join(HERE, "..", "target", "probe_r0581.patch")], cwd=tmp, check=True)
    cmd = ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-DAMINDS_FB_PROBE", "-I", os.path.join(REPO, "include"),
           "-I", os.path.join(HERE, "..", "target", "probe_src"), "-I", hal, "-I", os.path.join(REPO, "src", "hal", "rpi4"),
           "-o", exe, os.path.join(HERE, "..", "target", "probe_src", "fb_probe_r0581.c"),
           os.path.join(HERE, "probe_host_mock.c")]
    subprocess.run(cmd, check=True)
    return exe


def probe(exe, sc, par=None):
    a = [exe, sc] + ([str(par)] if par is not None else [])
    return subprocess.run(a, check=True, stdout=subprocess.PIPE).stdout.decode("ascii").split("\n")[:-1]


def write(tmp, name, lines, eol="\r\n", raw=None):
    p = os.path.join(tmp, name)
    with open(p, "wb") as f:
        f.write(raw if raw is not None else (eol.join(lines) + eol).encode("latin-1"))
    return p


def main(argv):
    reader = READER
    quiet = "--quiet" in argv
    if "--reader" in argv:
        reader = argv[argv.index("--reader") + 1]
    tmp = tempfile.mkdtemp(prefix="r0581_probe_inj.", dir=os.environ.get("TMPDIR"))
    exe = build(tmp)
    A, B = "r0581-probe-a", "r0581-probe-b"
    good = head(A) + probe(exe, "cap_rows", 2560)

    # (name, [logs as (file name, lines or raw bytes)], expected verdict per log, expected exit, substrings that must appear in the output)
    C = []

    def case(name, logs, verdicts, subs=()):
        C.append((name, logs, verdicts, CODES[verdicts[-1]], subs))

    case("I-H1 fixed cap 2,560: four buffers", [head(A) + probe(exe, "cap_rows", 2560)], ["FOUR"],
         ["virt_h=2560 for 784 x 572: 4 buffers", "NEXT: boot B", "as the 96 captures (2,560)"])
    case("I-H2 five buffers whatever the height", [head(A) + probe(exe, "cap_bufs", 5)], ["FIVE"],
         ["virt_h=2860", "offsets 0..2288 echoed exactly", "NEXT: B is not needed"])
    case("I-NOCAP the whole request granted", [head(A) + probe(exe, "cap_rows", 3432)], ["FIVE"], ["virt_h=3432", "6 buffers"])
    case("I-FEWER three buffers", [head(A) + probe(exe, "cap_rows", 1716)], ["FEWER"], ["3 buffers", "NEXT: boot B"])
    case("I-ZERO the virtual readback 0", [head(A) + probe(exe, "zero_virt")], ["FEWER"], ["(a readback of 0)"])
    case("I-REFUSED every request refused", [head(A) + probe(exe, "refuse_all")], ["REFUSED"],
         ["refused in both shapes (resp 0x80000001/0x80000000/0x80000001)", "B is not booted"])
    case("I-REFUSED1 only P1 refused", [head(A) + probe(exe, "refuse_first")], ["REFUSED"], ["P2 mid572"])
    case("I-ALIAS a base outside the uncached alias", [head(A) + probe(exe, "bad_alias")], ["BAD-GRANT"], ["a base outside the uncached alias"])
    case("I-IMPL an implausible answer", [head(A) + probe(exe, "implausible")], ["BAD-GRANT"], ["base or pitch 0"])
    case("I-GEOM the height changed by the firmware", [head(A) + probe(exe, "phys_changed")], ["GEOMETRY"], ["granted 784 x 512 for 784 x 572"])
    case("I-UNHON five granted, offset 4 not honoured", [head(A) + probe(exe, "unhonoured")], ["FIVE-UNHONOURED"], ["offset(s) 2288 echoed 1716"])
    case("I-ECHOFAIL five granted, the offset posts fail", [head(A) + probe(exe, "echo_fail")], ["FIVE-UNHONOURED"], ["echoed failed,failed"])
    case("I-HANG1 the board stops inside P1", [head(A) + probe(exe, "hang", 1)], ["INCOMPLETE"], ["no request printed", "P1 not printed"])
    case("I-HANG4 the board stops inside P4", [head(A) + probe(exe, "hang", 4)], ["INCOMPLETE"], ["the last request printed: P3", "P1 reads FOUR"])
    case("I-ORDER P7 differs from P1", [head(A) + probe(exe, "order")], ["FOUR"], ["P7 (P1 repeated) differs from P1"])
    case("I-EMPTY nothing captured", [b""], ["NO-OUTPUT"], ["0 bytes"])
    rnd = random.Random(581)
    case("I-NOISE noise only (a wrong baud rate)", [bytes(rnd.randrange(256) for _ in range(900))], ["NO-OUTPUT"], ["noise: the baud rate or the wiring"])
    case("I-STOP the boot stops at marker 3", [head(A, markers=("1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1",
                                                                 "3 building translation tables, enabling MMU + D-cache + I-cache"))],
         ["STOPPED-BEFORE"], ["[BOOT] 3 building translation tables"])
    case("I-WRONGB the B image booted in A's place", [head(B) + probe(exe, "cap_rows", 2560)], ["WRONG-IMAGE"], ["banner r0581-probe-b"])
    case("I-SHIPPED a shipped image booted (no fb-probe=on)",
         [head(A, cfg="layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on usb-host=on disk=Wb13_1.adf")
          + ["[SMP] cores 1-3 arrived 3/3"]], ["WRONG-IMAGE"], ["expected r0581-probe-a with fb-probe=on"])
    case("I-NOBANNER the banner lost", [[ln for ln in good if "Aminds IMAGE" not in ln]], ["WRONG-IMAGE"], ["cannot be attributed"])
    bad = [ln.replace(" bufs=4", " bufs=4x") if ln.startswith("[R0581P] req 3 ") else ln for ln in good]
    case("I-CORRUPT a request line corrupted", [bad], ["MALFORMED"], ["unparsed line"])
    bad = [ln.replace("ask=672x572", "ask=672x512") if ln.startswith("[R0581P] req 2 ") else ln for ln in good]
    case("I-TABLE an image whose table differs from the spec", [bad], ["MALFORMED"], ["the spec's row is mid572 672x572"])
    bad = [ln for ln in good if not ln.startswith("[R0581P] echo 1 ")]
    case("I-NOECHO P1 taken, its echo line missing", [bad], ["MALFORMED"], ["its echo line is missing"])
    case("I-LF the capture with LF line ends", [("lf", good)], ["FOUR"], ["4 buffers"])
    # probe B, read with A's (fixed cap) log
    case("I-B-RULE B moves the cap to 2 x 1500", [good, head(B) + probe(exe, "maxfbh", 1500)], ["FOUR", "FIVE"],
         ["the rule's fingerprint, 2 x max_framebuffer_height = 3000", "COMPARE: B moved the cap: P1 virt_h 2560 (A) -> 3000 (B); the 2 x",
          "NEXT: with the line max_framebuffer_height=1500 the frame has five buffers"])
    case("I-B-NONE B does not move the cap", [good, head(B) + probe(exe, "cap_rows", 2560)], ["FOUR", "FOUR"],
         ["COMPARE: B did not move the cap: P1 virt_h 2560 in both", "NEXT: his 3 a", "not 2 x 1500 = 3000"])
    case("I-B-OTHER B moves the cap by another rule", [good, head(B) + probe(exe, "maxfbh", 1600)], ["FOUR", "FIVE"],
         ["COMPARE: B moved the cap: P1 virt_h 2560 (A) -> 3200 (B)\n"])
    case("I-B-SHORT B moves the cap, not to five", [good, head(B) + probe(exe, "maxfbh", 1300)], ["FOUR", "FOUR"],
         ["COMPARE: B moved the cap: P1 virt_h 2560 (A) -> 2600 (B)", "NEXT: his 3 a"])
    case("I-B-REFUSED B breaks the allocation", [good, head(B) + probe(exe, "refuse_all")], ["FOUR", "REFUSED"],
         ["COMPARE: no comparison - P1 not taken in B", "never ship the line"])
    case("I-B-EMPTY B prints nothing", [good, b""], ["FOUR", "NO-OUTPUT"], ["never ship the line"])
    case("I-B-WRONGA A's image booted as B", [good, head(A) + probe(exe, "maxfbh", 1500)], ["FOUR", "WRONG-IMAGE"], ["expected r0581-probe-b"])
    case("I-B-LOWER B lowers the cap", [good, head(B) + probe(exe, "cap_rows", 2288)], ["FOUR", "FOUR"], ["COMPARE: B LOWERED the cap"])

    fails = 0
    for name, logs, verdicts, code, subs in C:
        paths = []
        for j, lg in enumerate(logs):
            fn = "%s_%d.log" % (name.split()[0], j)
            if isinstance(lg, bytes):
                paths.append(write(tmp, fn, None, raw=lg))
            elif isinstance(lg, tuple):
                paths.append(write(tmp, fn, lg[1], eol="\n"))
            else:
                paths.append(write(tmp, fn, lg))
        r = subprocess.run([sys.executable, "-I", "-B", reader] + paths, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        out = r.stdout.decode("latin-1")
        got = [ln.split(":")[1].split(" - ")[0].strip() for ln in out.split("\n") if ln.startswith("VERDICT ")]
        miss = [s for s in subs if s not in out]
        ok = (got == verdicts and r.returncode == code and not miss)
        if not ok:
            fails += 1
        if not ok or not quiet:
            print("%s %s: verdicts %s (want %s), exit %d (want %d)%s" % ("PASS" if ok else "FAIL", name, got, verdicts, r.returncode, code,
                                                                       "" if not miss else "; missing %s" % miss))
            if not ok and not quiet:
                print("    " + out.replace("\n", "\n    "))
    print("INJECT: %d cases, %d FAIL" % (len(C), fails))
    shutil.rmtree(tmp)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
