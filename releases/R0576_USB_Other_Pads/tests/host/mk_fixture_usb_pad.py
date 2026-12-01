# mk_fixture_usb_pad.py - R0576 (a copy of R0574's mk_fixture_usb_ptr.py, which it does not edit; Gate 3, 2026-12-01): cuts THE FIXTURE of tests/check_usb_worker.sh's K rows (fixture_usb_pad/) from a usb-pad image's ELF and build directory (the K lists of ADR-0090 A5.3), as R0568's
# fixture_usb_worker/ was cut from its ELF (verify has no image: the self-test, K rows and mutants included, runs on the cut).
#   usage: python3 -I -B mk_fixture_usb_pad.py <aminds_rpi4_boot.elf> <CMakeFiles/aminds_rpi4_boot.dir> <out-dir>
# dis.txt: the functions of the worker range, the K range, smp_idle and the assembly's labels, and am_keymap_validate (MK1c's target); nm.txt: the ELF's nm -S whole;
# objs/: the four worker objects' nm and objdump -h; kb/: the six K objects' nm and objdump -h (<name>.obj.nm, <name>.obj.h); kb/build.make and kb/flags.make: the compile
# command lines of the six objects (their object paths normalised to CMakeFiles/aminds_rpi4_boot.dir/<name>.obj) and C_FLAGS; base_smp_entry.S: R0568's.
import os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tests"))
import usb_worker_scan as S
elf, bdir, out = sys.argv[1:4]
os.makedirs(out + "/objs", exist_ok=True); os.makedirs(out + "/kb", exist_ok=True)
T = lambda n, a: subprocess.run([os.environ.get(n.upper(), "aarch64-none-elf-" + n)] + a, capture_output=True, text=True).stdout
dis, nm = T("objdump", ["-d", elf]), T("nm", ["-S", elf])
open(out + "/nm.txt", "w").write(nm)
F = S.parse_dis(dis)
I = S.load_k(bdir, ROOT, [(n, int(a, 16), int(s, 16)) for a, s, t, n in (l.split() for l in nm.splitlines() if len(l.split()) == 4)], {l.split()[3]: l.split()[2] for l in nm.splitlines() if len(l.split()) == 4})[0]
rng = S.reach(F, "usbh_worker_step", frozenset(I["kext"]))
kr, _, _ = S.k_closure(F, I, S.K_ENTRIES)
keep = set(rng) | kr | {f for f in F if f == "smp_idle" or f == "smp_usb_worker" or f.startswith("uw_")} | {"am_keymap_validate", "usbh_hw_rd32", "am_hid_descriptor_walk", "am_pad_quirk_cpro", "usbh_ptr_pad_walk", "am_hid_select", "am_hid_select_project"}
blocks, cur, keepb = [], None, False
for l in dis.split("\n"):
    m = re.match(r"^([0-9a-f]+) <(.+)>:$", l.strip())
    if m: keepb = m.group(2) in keep; cur = []
    if keepb: blocks.append(l)
open(out + "/dis.txt", "w").write("\n".join(blocks) + "\n")
for u in ["usb_worker", "usb_xhci", "usb_enum", "usb_hub"]:
    o = "%s/%s.c.obj" % (bdir, u)
    open("%s/objs/%s.c.obj.nm" % (out, u), "w").write(T("nm", [o])); open("%s/objs/%s.c.obj.h" % (out, u), "w").write(T("objdump", ["-h", o]))
bm = open(bdir + "/build.make", errors="replace").read(); fl = open(bdir + "/flags.make", errors="replace").read()
cf = re.search(r"^C_FLAGS = .*$", fl, re.M).group(0)
open(out + "/kb/flags.make", "w").write(cf + "\n")
lines = []
for u in S.K_SRC:
    for root, _, files in os.walk(bdir):
        if u + ".obj" in files:
            pth = os.path.join(root, u + ".obj"); rel = "CMakeFiles/aminds_rpi4_boot.dir/" + os.path.relpath(pth, bdir)
            m = re.search(r"^\t(\S*gcc) (.*) -o %s -c .*$" % re.escape(rel), bm, re.M)
            norm = "CMakeFiles/aminds_rpi4_boot.dir/%s.obj" % u
            lines.append("\taarch64-none-elf-gcc %s -o %s -c %s" % (m.group(2), norm, S.K_SRC[u]))
            open("%s/kb/%s.obj.nm" % (out, u), "w").write(T("nm", [pth])); open("%s/kb/%s.obj.h" % (out, u), "w").write(T("objdump", ["-h", pth]))
            break
open(out + "/kb/build.make", "w").write("\n".join(lines) + "\n")
print("fixture written to %s (%d functions in dis.txt)" % (out, len(keep)))
