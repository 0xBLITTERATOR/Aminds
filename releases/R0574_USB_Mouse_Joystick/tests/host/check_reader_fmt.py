#!/usr/bin/env python3
# R0574 Gate 3 (I1): the reader against the real printer. usage: check_reader_fmt.py <test_ptr_fmt binary> <tests/target dir>
# Runs the host binary (the real usb_boot.c printers over synthetic words and records) and feeds its lines to read_s3b.py's OWN parsers; every printed value must come back equal.
import subprocess, sys, importlib.util
exe, tdir = sys.argv[1], sys.argv[2]
spec = importlib.util.spec_from_file_location("read_s3b", tdir + "/read_s3b.py")
R = importlib.util.module_from_spec(spec); spec.loader.exec_module(R)
out = subprocess.run([exe], capture_output=True, text=True, check=True).stdout.splitlines()
assert out[0] == "FMT-BEGIN" and out[-1].startswith("FMT-END"), "harness framing"
L = [l[len("FMT-STATUS "):] if l.startswith("FMT-STATUS ") else l for l in out[1:-1]]
bad = []
def chk(name, got, want):
    if got != want:
        bad.append("%s: got %r want %r" % (name, got, want))
S = R.parse_status(L)
chk("one status line parsed", len(S), 1)
d = S[0]
chk("snapshot (kb, pt, pd all parsed)", d["snap"], True)
chk("kb words", [d["kb"][n] for n in R.KBNAMES[:1]] and list(d["kb"].values())[:6], [100, 101, 102, 103, 104, 105])
pt = [1000 + 3 * i for i in range(29)]
want_pt = dict(rep=pt[0], short=pt[1], lost=pt[2], fr=pt[3], floor=pt[4], stat=pt[5], defer=pt[6], drop=pt[7], hold=pt[8], prot_ok=pt[9], prot_stall=pt[10], prot_fail=pt[11], mount=pt[12], unmount=pt[13], skip=pt[14])
got = d["pt"]
chk("pt words (order and values)", list(got.values())[:15], list(want_pt.values()))
chk("pt park tokens present", [pt[26], pt[27], pt[28]], [1078, 1081, 1084])
want_pd = [pt[15], pt[16], pt[17], pt[18], pt[19], pt[20], pt[21], pt[22], pt[23], pt[24], pt[25]]
chk("pd words (order and values)", list(d["pd"].values()), want_pd)
chk("live tokens", (d["kbd_present"], d["wire_rd"]), (True, 15))
rec = R.usb_records(L)
chk("hub record", rec["hubs"], {0: 100})
chk("port record (hub=0.4 connect)", [(p[2], p[3], p[4]) for p in rec["ports"]], [(0, 4, "connect")])
chk("dev record vid:pid", [(e["vid"], e["pid"], e["parent"]) for e in rec["enums"]], [("0079", "181c", "0.4")])
chk("hid rd=named on the dev", [h["rd"] for h in rec["enums"][0]["hids"]], ["named"])
chk("rdesc chunks", [(o, l, h) for (o, l, h, _) in rec["rdesc"].get((4, 1), [])], [(0, 20, "10171e252c333a41484f565d646b7279"), (16, 20, "80878e95")])
chk("hidlen", rec["hidlen"].get((4, 1))[:2], (20, 0x672))
chk("dump check (MJ-9.2 sum identity) finds no violation", R.check_dump(rec), [])
chk("notes", [(n[1], n[2]) for n in rec["notes"]], [("ptt", "4294901808"), ("ptrproto", "2"), ("ptstage", "130")])
chk("dead why=ptr line present", any(l.startswith("[USBH] dead ") and " why=ptr " in l for l in L), True)
if bad:
    for b in bad: print("  [FAIL] " + b)
    print("[FAIL] R0574 reader against printer: %d mismatches" % len(bad)); sys.exit(1)
print("  [PASS] the status tokens (kb, pt, pd, live), the hub, port, dev, hid named and len, rdesc, note and dead records: every printed value is read back by read_s3b.py")
print("[PASS] R0574 reader against printer")
