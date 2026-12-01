#!/usr/bin/env python3
"""R0576 Gate 3 (T-READER): the reader against the REAL printer. usage: check_reader_fmt_pad.py <test_pad_fmt binary> <tests/target dir>
Runs the host binary twice (the real usb_boot.c printers built with AM_CORES_USB_PAD over synthetic records and stat words; the second run with a torn snapshot) and feeds its lines to read_s4.py's
OWN parsers (PADCLS, PX, and R0574's status parser it reuses): every printed value must come back equal, every verdict name must be OP-11.1's, and the torn line must read as torn (" px: -")."""
import importlib.util, subprocess, sys
exe, tdir = sys.argv[1], sys.argv[2]
sys.dont_write_bytecode = True
sp = importlib.util.spec_from_file_location("read_s4_fmt", tdir + "/read_s4.py")
R4 = importlib.util.module_from_spec(sp); sp.loader.exec_module(R4)
NAMES = ["driven", "notjoy", "struct", "long", "malformed", "pushdeep", "extusage", "fieldbig", "multipkt", "poolfull", "toorid"]
bad = []
def chk(name, got, want):
    if got != want:
        bad.append("%s: got %r want %r" % (name, got, want))
out = subprocess.run([exe], capture_output=True, text=True, check=True).stdout.splitlines()
chk("framing", (out[0], out[-1]), ("FMT-BEGIN", "FMT-END torn=0"))
want = [dict(kv.split("=") for kv in l.split()[1:]) for l in out if l.startswith("FMT-WANT ")]
L = [l[len("FMT-STATUS "):] if l.startswith("FMT-STATUS ") else l for l in out[1:-1] if not l.startswith("FMT-WANT ")]
got = [R4.PADCLS.match(l.strip()) for l in L if l.startswith("[USBH] padcls ")]
chk("every PADCLS line parses (read_s4.PADCLS)", [g is not None for g in got], [True] * len(want))
chk("PADCLS count", len(got), len(want))
for w, m in zip(want, got):
    if m is None:
        continue
    app = int(w["app"], 16)
    app_s = "none" if app == 0xFFFFFFFF else "%x:%x" % (app >> 16, app & 0xFFFF)
    fields = "coll=0/%s verdict=%s app=%s rid=%s cand=%s extra=%s len=%s/%s mps=%s" % (w["ncoll"], NAMES[int(w["v"])], app_s, w["rid"], w["cand"], w["extra"], w["slen"], w["plen"], w["mps"])
    tag = "slot %s if %s %s" % (w["slot"], w["if"], NAMES[int(w["v"])])
    chk(tag + " slot/if", (m.group(2), m.group(3)), (w["slot"], w["if"]))
    chk(tag + " fields (OP-11.1's line, the form rdesc_check.py predicts)", m.group(4), fields)
    chk(tag + " verdict", m.group(5), NAMES[int(w["v"])])
    chk(tag + " dt ticks/us (fake counter 1 MHz)", (m.group(7), m.group(8)), (w["dt"], w["dt"]))
    chk(tag + " f", m.group(9), "0x%02x" % int(w["f"]))
S = R4.parse_px(R4.R.parse_status(L))
chk("one status line", len(S), 1)
if S:
    chk("the full snapshot (kb, pt, pd and px)", S[0]["full"], True)
    chk("px words (order and values)", [S[0]["px"][k] for k in R4.PXNAMES], [5000 + 7 * i for i in range(16)])
for args, form in ((["torn"], " usb: torn"), (["torn", "kbonly"], " kb: - pt: - pd: - px: -")):
    out2 = subprocess.run([exe] + args, capture_output=True, text=True, check=True).stdout.splitlines()
    L2 = [l[len("FMT-STATUS "):] if l.startswith("FMT-STATUS ") else l for l in out2[1:-1]]
    S2 = R4.parse_px(R4.R.parse_status(L2))
    chk("torn %r: one status line" % form, len(S2), 1)
    if S2:
        chk("torn %r: the printed form, read as torn" % form, (form in S2[0]["line"], S2[0]["full"], S2[0]["px"]), (True, False, None))
        chk("torn %r: the reader's torn count" % form, R4.torn_rule(S2)[0], 1)
if bad:
    for b in bad:
        print("  [FAIL] " + b)
    print("[FAIL] R0576 reader against printer: %d mismatches" % len(bad)); sys.exit(1)
print("  [PASS] %d PADCLS records (every verdict of OP-4.6) and the px token (sixteen words) printed by usb_boot.c are read back equal by read_s4.py; both torn forms (' usb: torn' and ' kb: - pt: - pd: - px: -') read as torn" % len(want))
print("[PASS] R0576 reader against printer")
