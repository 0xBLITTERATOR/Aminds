#!/usr/bin/env python3
"""R0534 (specs/substrate_probe.md 3.4) - compare the board's low-memory digests with the three open-stub builds.

  python3 -I compare_stub_dump.py <capture> <armstub8.S> [--toolchain <bin-dir>]
  python3 -I compare_stub_dump.py --selftest <armstub8.S> [--toolchain <bin-dir>]

<armstub8.S> is a copy the READER fetched (it is never in the repository; ADR-0073 item 3: cited at a pin, never copied):
    curl -O https://raw.githubusercontent.com/raspberrypi/tools/439b6198a9b340de5998dd14a26a0d9d38a6bcac/armstubs/armstub8.S
The tool REFUSES any copy whose sha256 is not R0533's pin.  It builds the three variants with docs/sources/stub_build_recipe.sh's recipe in a
temporary directory (removed on exit), computes the same fifteen FNV-1a 64 digests the probe prints over each build, and prints, per build:
  - the windows the build DEFINES (inside its size: the 256-byte armstub8 build defines 000-0D7, seven of the fifteen windows; the two
    512-byte builds define all fifteen), how many equal the board's digest, the first window that differs;
  - whether the raw words d8, e0, e8 equal the build's, and, REPORTED and NEVER COMPARED, f0, f8 and fc as read (the firmware patches 0xF0-0xFF).
Verdict words: MATCH armstub8-gic | MATCH armstub8 | MATCH armstub8-gic-highperi (every window the build defines equal, d8/e0/e8 equal) or NO MATCH.
At most one MATCH can hold: the builds differ in windows 000 (plain against GIC) and 0A0, 140 (GIC against high-peripheral), which the tool asserts
about the builds BEFORE it reads the capture.  It stores no stub byte in the repository, writes none outside its temporary directory, and decodes
no non-matching dump.  A NO MATCH leaves the cause open - a different (closed) stub, or the firmware's source having moved from the pin.
Exit codes: 0 verdict printed (MATCH or NO MATCH), 2 refused / usage / build or parse error.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile

PIN = "a8b323ec705e12d4dbfe8140cc935e30c6028f927a732c7d32928a9a57ccc09a"
HERE = os.path.dirname(os.path.abspath(__file__))
RECIPE = os.path.normpath(os.path.join(HERE, "../../docs/sources/stub_build_recipe.sh"))
WINDOWS = [(s, 32) for s in range(0x000, 0x0C0, 0x20)] + [(0x0C0, 24)] + [(s, 32) for s in range(0x100, 0x200, 0x20)]
BUILDS = ["armstub8", "armstub8-gic", "armstub8-gic-highperi"]
BASIS, PRIME, MASK = 0xCBF29CE484222325, 0x100000001B3, (1 << 64) - 1


def fnv1a64(data):
    h = BASIS
    for b in data:
        h = ((h ^ b) * PRIME) & MASK
    return h


def die(msg):
    print("compare_stub_dump: " + msg)
    sys.exit(2)


def digests(blob):
    """{window start: digest} for the windows wholly inside blob."""
    return {s: fnv1a64(blob[s:s + n]) for s, n in WINDOWS if s + n <= len(blob)}


def build_all(src, toolchain, work):
    cmd = ["bash", RECIPE, src, work]
    if toolchain:
        cmd.append(toolchain)
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        die("the recipe failed:\n" + r.stdout + r.stderr)
    blobs = {}
    for b in BUILDS:
        with open(os.path.join(work, b + ".bin"), "rb") as f:
            blobs[b] = f.read()
    return blobs


def assert_distinct(blobs):
    d = {b: digests(blobs[b]) for b in BUILDS}
    if d["armstub8"][0x000] == d["armstub8-gic"][0x000]:
        die("the plain and the GIC builds do not differ in window 000: the one-MATCH argument fails")
    for w in (0x0A0, 0x140):
        if d["armstub8-gic"][w] == d["armstub8-gic-highperi"][w]:
            die("the GIC and high-peripheral builds do not differ in window %03X: the one-MATCH argument fails" % w)
    return d


def parse_capture(path):
    txt = open(path, encoding="utf-8", errors="replace").read().replace("\r", "")
    cap = {"dig": {}}
    m = re.search(r"^\[SUBSTRATE\] spin: d8=0x([0-9A-F]{16}) e0=0x([0-9A-F]{16}) e8=0x([0-9A-F]{16}) f0=0x([0-9A-F]{16})$", txt, re.M)
    if m:
        cap["spin"] = [int(x, 16) for x in m.groups()]
    m = re.search(r"^\[SUBSTRATE\] fw: f8=0x([0-9A-F]{8}) fc=0x([0-9A-F]{8})$", txt, re.M)
    if m:
        cap["fw"] = [int(x, 16) for x in m.groups()]
    for m in re.finditer(r"^\[SUBSTRATE\] dig ([0-9A-F]{3}) \+(\d+): 0x([0-9A-F]{16})$", txt, re.M):
        cap["dig"][int(m.group(1), 16)] = int(m.group(3), 16)
    return cap


def compare(cap, blobs, dig):
    verdicts = []
    if "spin" not in cap or len(cap["dig"]) == 0:
        die("the capture has no spin line / no dig lines (a probe that ended before 'step mem')")
    print("capture: %d of 15 dig lines; spin %s; fw %s" % (len(cap["dig"]), "present", "present" if "fw" in cap else "absent"))
    for b in BUILDS:
        blob = blobs[b]
        defined = sorted(dig[b])
        eq, first = 0, None
        missing = [w for w in defined if w not in cap["dig"]]
        for w in defined:
            if w in cap["dig"] and cap["dig"][w] == dig[b][w]:
                eq += 1
            elif first is None:
                first = w
        words = {}
        for name, off in (("d8", 0xD8), ("e0", 0xE0), ("e8", 0xE8)):
            words[name] = int.from_bytes(blob[off:off + 8], "little") == cap["spin"][("d8", "e0", "e8").index(name)]
        ok = eq == len(defined) and not missing and all(words.values())
        print("%-24s %3d bytes: defines %2d windows, %2d equal to the board's%s%s; d8/e0/e8 equal to the build's: %s/%s/%s -> %s" % (
            b, len(blob), len(defined), eq, (", first difference at window %03X" % first) if first is not None else "",
            (", %d defined window(s) absent from the capture" % len(missing)) if missing else "",
            words["d8"], words["e0"], words["e8"], "equal" if ok else "not equal"))
        if ok:
            verdicts.append(b)
    s = cap["spin"]
    print("reported, never compared: f0=0x%016X%s" % (s[3], ("; f8=0x%08X fc=0x%08X" % tuple(cap["fw"])) if "fw" in cap else ""))
    if len(verdicts) > 1:
        die("more than one build matches: the distinctness assertion should have refused this")
    word = ("MATCH " + verdicts[0]) if verdicts else "NO MATCH"
    print("VERDICT: " + word)
    return word


def selftest(src, toolchain, work):
    blobs = build_all(src, toolchain, work)
    dig = assert_distinct(blobs)
    print("selftest: the three builds are %s bytes; distinctness asserted" % "/".join(str(len(blobs[b])) for b in BUILDS))
    expect = {b: "MATCH " + b for b in BUILDS}
    ok = True
    for b in BUILDS:
        # a synthetic board: this build's bytes in low memory (zero-extended), the firmware's patch over 0xF0-0xFF
        mem = bytearray(blobs[b].ljust(0x200, b"\0"))
        mem[0xF0:0xF8] = (0x5afe570b).to_bytes(8, "little")[::-1]  # the firmware rewrites these; digests exclude them
        cap = {"spin": [int.from_bytes(mem[o:o + 8], "little") for o in (0xD8, 0xE0, 0xE8, 0xF0)], "fw": [0x1000, 0x80000],
               "dig": {s: fnv1a64(bytes(mem[s:s + n])) for s, n in WINDOWS if b != "armstub8" or s + n <= 0x100}}
        print("--- synthetic board running %s" % b)
        got = compare(cap, blobs, dig)
        ok &= got == expect[b]
    mem = bytearray(blobs["armstub8-gic"].ljust(0x200, b"\0"))
    mem[0x150] ^= 0xFF
    cap = {"spin": [0, 0, 0, 0], "dig": {s: fnv1a64(bytes(mem[s:s + n])) for s, n in WINDOWS}}
    print("--- synthetic board: the GIC build with one byte changed in window 140")
    got = compare(cap, blobs, dig)
    ok &= got == "NO MATCH"
    print("selftest %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main():
    args = sys.argv[1:]
    toolchain = None
    if "--toolchain" in args:
        i = args.index("--toolchain")
        toolchain = args[i + 1]
        del args[i:i + 2]
    st = "--selftest" in args
    if st:
        args.remove("--selftest")
    if (st and len(args) != 1) or (not st and len(args) != 2):
        die("usage: compare_stub_dump.py <capture> <armstub8.S> [--toolchain DIR] | --selftest <armstub8.S>")
    cap_path, src = (None, args[0]) if st else (args[0], args[1])
    try:
        got = hashlib.sha256(open(src, "rb").read()).hexdigest()
    except OSError as e:
        die("cannot read %s: %s" % (src, e))
    if got != PIN:
        die("REFUSED: %s has sha256 %s, not R0533's pin %s (raspberrypi/tools 439b6198, armstubs/armstub8.S); fetch the pinned copy" % (src, got, PIN))
    work = tempfile.mkdtemp(prefix="r0534_stub.")
    try:
        if st:
            rc = selftest(src, toolchain, work)
            sys.exit(rc)
        cap = parse_capture(cap_path)
        blobs = build_all(src, toolchain, work)
        dig = assert_distinct(blobs)
        compare(cap, blobs, dig)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
