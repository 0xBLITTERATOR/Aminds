#!/usr/bin/env bash
#
# R0583 THE SCAN MUTANTS ON A REAL NEON IMAGE (specs/neon_paths.md revision 4, NP-6.4, NP-11: MS2-MS6, MS8, MS9, MS10, MS11, MS13, MS15-MS18).
# Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
#   mutate_scan_r0583.sh <aminds_rpi4_boot.elf> <kernel8.img>      (an image of THIS tree built with the kernels: its banner says simd=neon)
#
# Not in `verify` (it needs the Arm toolchain and a linked image, as check_den_worker.sh does); run at Gate 3 on the delivered F image's ELF
# and recorded. Each mutant changes ONE thing the boot-image check reads - the disassembly or the symbol list (through pass-through wrappers
# of the real objdump / nm that add, drop or rewrite lines), the tools directory (a copy), the image's banner (a copy), or the argument - and
# the check's FP/SIMD section must then print [FAIL]. M0 (no change) must print the permit scan's PASS and no [FAIL] in the section. MS10 is
# the configure refusal (three board configures in scratch directories). A pattern the mutant needs and cannot find stops the runner (exit 3).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
ELF="${1:?usage: mutate_scan_r0583.sh <elf> <kernel8.img>}"; IMG="${2:?usage}"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export R0583_ROOT="${ROOT}" R0583_ELF="$(cd "$(dirname "${ELF}")" && pwd)/$(basename "${ELF}")" R0583_IMG="$(cd "$(dirname "${IMG}")" && pwd)/$(basename "${IMG}")" R0583_TCB="${TCB}"
exec python3 -I - <<'PY'
import os, re, shutil, stat, subprocess, sys, tempfile
ROOT = os.environ["R0583_ROOT"]; ELF = os.environ["R0583_ELF"]; IMG = os.environ["R0583_IMG"]; TCB = os.environ["R0583_TCB"]
OBJDUMP = os.path.join(TCB, "aarch64-none-elf-objdump"); NM = os.path.join(TCB, "aarch64-none-elf-nm"); READELF = os.path.join(TCB, "aarch64-none-elf-readelf")
for t in (OBJDUMP, NM, READELF):
    if not os.access(t, os.X_OK):
        print("[FAIL] the Arm toolchain is not at %s" % TCB); sys.exit(2)
W = tempfile.mkdtemp(prefix="r0583_scan.", dir=os.environ.get("TMPDIR"))
os.environ["LC_ALL"] = "C"
rc = 0

FAKE = r'''#!/usr/bin/env python3
# a pass-through wrapper (R0583 scan mutants): runs the real tool, then drops / adds the lines the mutant names in $R0583_FAKE_DIR
import os, subprocess, sys
real = %(real)r
isdump = %(isdump)s
tag = %(tag)r
out = subprocess.run([real] + sys.argv[1:], capture_output=True, text=True).stdout
d = os.environ.get("R0583_FAKE_DIR", "")
def rd(n):
    p = os.path.join(d, tag + "_" + n)
    return open(p).read() if os.path.isfile(p) else None
if isdump and "-d" not in sys.argv[1:]:
    sys.stdout.write(out)
    sys.exit(0)
lines = out.split("\n")
dr = rd("drop")
if dr is not None:
    if isdump:
        rng = [tuple(int(x, 16) for x in l.split()) for l in dr.split("\n") if l.strip()]
        def keep(l):
            f = l.split()
            if not f or not f[0].endswith(":"):
                return True
            try:
                a = int(f[0][:-1], 16)
            except ValueError:
                return True
            return not any(lo <= a < hi for lo, hi in rng)
    else:
        names = set(dr.split())
        def keep(l):
            f = l.split()
            return not (f and f[-1] in names)
    lines = [l for l in lines if keep(l)]
ad = rd("add")
if ad is not None:
    lines += ad.split("\n")
sys.stdout.write("\n".join(lines) + "\n")
'''

def mkfake(name, real, isdump):
    p = os.path.join(W, name)
    open(p, "w").write(FAKE % {"real": real, "isdump": "True" if isdump else "False", "tag": name})
    os.chmod(p, 0o755)
    return p

FOBJ = mkfake("objdump", OBJDUMP, True)
FNM = mkfake("nm", NM, False)

nm = subprocess.run([NM, "-S", "--defined-only", ELF], capture_output=True, text=True).stdout
syms = {}
for l in nm.split("\n"):
    f = l.split()
    if len(f) == 4:
        syms.setdefault(f[3], []).append((int(f[0], 16), int(f[1], 16)))
def sym(name):
    if name not in syms:
        print("  RUNNER ERROR: %s is not in the ELF's symbols" % name); sys.exit(3)
    return syms[name][0]
den_lo, den_sz = sym("am_den_spr_step_neon"); pa_lo, pa_sz = sym("am_pa_tap_neon")
rep_lo, _ = sym("am_denise_replay")
paula_site = [s for s in syms if s.startswith("bus_pa_through") or s.startswith("am_paula_process")]
pa_site_lo = syms[paula_site[0]][0][0] if paula_site else rep_lo

def section(out):
    m = re.search(r"=== Checking for floating-point/SIMD instructions ===\n(.*?)(?==== Checking kernel8)", out, re.S)
    return m.group(1) if m else "(no FP/SIMD section)"

def run(tools=os.path.join(ROOT, "tools"), img=IMG, arg=None, fake=None):
    fd = os.path.join(W, "fake_cur")
    shutil.rmtree(fd, ignore_errors=True); os.makedirs(fd)
    for k, v in (fake or {}).items():
        open(os.path.join(fd, k), "w").write(v)
    env = dict(os.environ, R0583_FAKE_DIR=fd, RPI4_OBJDUMP=FOBJ, RPI4_NM=FNM, RPI4_READELF=READELF, TMPDIR=os.environ.get("TMPDIR", "/tmp"))
    cmd = ["bash", os.path.join(tools, "check_rpi4_boot_image.sh")] + (["--expect-simd", arg] if arg else []) + [ELF, img]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    return section(r.stdout), r.returncode

def line(addr, enc, mn, ops):
    return "%8x:\t%s \t%s\t%s" % (addr, enc, mn, ops)

def expect(id, what, sec, want="[FAIL]"):
    global rc
    if want in sec:
        hit = [l.strip() for l in sec.split("\n") if "[FAIL]" in l]
        print("  [PASS] %s (%s): KILLED: %s" % (id, what, (hit[0] if hit else want)[:170]))
    else:
        print("  [FAIL] %s (%s): SURVIVED: %r" % (id, what, sec.strip()[:300])); rc = 1

def tools_copy(tag, edit=None):
    t = os.path.join(W, "tools_" + tag)
    shutil.copytree(os.path.join(ROOT, "tools"), t)
    if edit:
        edit(t)
    return t

def sub(path, old, new):
    s = open(path).read()
    if s.count(old) != 1:
        print("  RUNNER ERROR: %r found %d times in %s" % (old[:50], s.count(old), path)); sys.exit(3)
    open(path, "w").write(s.replace(old, new))

print("=== R0583 scan mutants on %s (am_den_spr_step_neon 0x%x+%d, am_pa_tap_neon 0x%x+%d) ===" % (ELF, den_lo, den_sz, pa_lo, pa_sz))
try:
    sec, code = run()
    if "[PASS] FP/SIMD only inside the permitted kernels" in sec and "[PASS] permit scan controls hold" in sec and "[FAIL]" not in sec:
        print("  [PASS] M0: the image passes the permit scan: %s" % [l.strip() for l in sec.split("\n") if "[PASS] FP/SIMD only" in l][0][:200])
    else:
        print("  [FAIL] M0: %r" % sec[:400]); rc = 1
    AND = ("4e201c00", "and", "v0.16b, v0.16b, v0.16b")
    expect("MS2", "SIMD in a non-permitted function (the flag removed image-wide)", run(fake={"objdump_add": line(rep_lo + 4, *AND)})[0])
    expect("MS5", "SIMD inlined into the kernel's caller (%s)" % (paula_site[0] if paula_site else "am_denise_replay"), run(fake={"objdump_add": line(pa_site_lo + 8, *AND)})[0])
    expect("MS3a", "the permit list emptied", run(tools=tools_copy("ms3a", lambda t: open(os.path.join(t, "rpi4_fpsimd_permitted.txt"), "w").write("# empty\n")))[0])
    expect("MS3b", "the permit list removed", run(tools=tools_copy("ms3b", lambda t: os.remove(os.path.join(t, "rpi4_fpsimd_permitted.txt"))))[0])
    expect("MS4a", "a wildcard name in the list", run(tools=tools_copy("ms4a", lambda t: sub(os.path.join(t, "rpi4_fpsimd_permitted.txt"), "symbol am_den_spr_step_neon\n", "symbol am_den_*\n")))[0])
    expect("MS4b", "a prefix name in the list", run(tools=tools_copy("ms4b", lambda t: sub(os.path.join(t, "rpi4_fpsimd_permitted.txt"), "symbol am_den_spr_step_neon\n", "symbol am_den_spr_step\n")))[0])
    expect("MS4c", "a look-alike name in the list", run(tools=tools_copy("ms4c", lambda t: sub(os.path.join(t, "rpi4_fpsimd_permitted.txt"), "symbol am_pa_tap_neon\n", "symbol am_pa_tap_neon_x\n")))[0])
    expect("MS6", "--permit ignored by the filter", run(tools=tools_copy("ms6", lambda t: sub(os.path.join(t, "rpi4_fpsimd_filter.sh"), "    WITHADDR=1\n", "    WITHADDR=0\n")))[0])
    expect("MS8", "fadd inside a permitted kernel", run(fake={"objdump_add": line(den_lo + 4, "1e232841", "fadd", "s1, s2, s3")})[0])
    expect("MS9a", "a listed name not in the ELF", run(tools=tools_copy("ms9a", lambda t: open(os.path.join(t, "rpi4_fpsimd_permitted.txt"), "a").write(
        "symbol am_xx_neon\nadd\tv.8b,v.8b,v.8b\tC7.2.2\tC7-2943..C7-2944\tADD (vector)\n")))[0])
    expect("MS9b", "the image lost its kernels (symbols and code gone, the token kept)",
           run(fake={"nm_drop": "am_den_spr_step_neon am_pa_tap_neon",
                     "objdump_drop": "%x %x\n%x %x\n" % (den_lo, den_lo + den_sz, pa_lo, pa_lo + pa_sz)})[0])
    blob = open(IMG, "rb").read()
    if blob.count(b" simd=neon") < 1:
        print("  RUNNER ERROR: the image has no ' simd=neon' token"); sys.exit(3)
    img2 = os.path.join(W, "notoken.img"); open(img2, "wb").write(blob.replace(b" simd=neon", b" simd=xxxx"))
    expect("MS9c", "--expect-simd neon on an image without the token (a build that never got AM_SIMD_NEON)", run(img=img2, arg="neon")[0])
    expect("MS9d", "--expect-simd scalar on the NEON image", run(arg="scalar")[0])
    expect("MS9e", "no argument, the token removed, the kernels kept (judged scalar: the kernel symbols and SIMD fail it)", run(img=img2)[0])
    expect("MS11", "a third kernel symbol with SIMD, not on the list", run(fake={"nm_add": "%016x 0000000000000010 t am_zz_neon" % (rep_lo + 0x40),
                                                                              "objdump_add": line(rep_lo + 0x44, *AND)})[0])
    for k, (enc, mn, ops) in {"suqadd": ("0e203820", "suqadd", "v0.8b, v1.8b"), "usqadd": ("2e203820", "usqadd", "v0.8b, v1.8b"),
                              "sqadd": ("0ea10c00", "sqadd", "v0.2s, v0.2s, v1.2s"), "sqrshrn": ("0f229e11", "sqrshrn", "v17.2s, v16.2d, #30")}.items():
        expect("MS13-" + k, "%s inside a permitted kernel" % k, run(fake={"objdump_add": line(pa_lo + 8, enc, mn, ops)})[0])
    expect("MS15", "a SIMD line one byte past a kernel's end, no symbol of its own", run(fake={"objdump_add": line(den_lo + den_sz, *AND)})[0])
    expect("MS16", "two definitions of a permitted name", run(fake={"nm_add": "%016x %016x t am_den_spr_step_neon" % (rep_lo, den_sz)})[0])
    expect("MS17", "a bl inside a kernel", run(fake={"objdump_add": "%8x:\t94000000 \tbl\t%x <am_denise_replay>" % (den_lo + 8, rep_lo)})[0])
    expect("MS18", "an integer-NEON instruction not on the kernel's list (eor)", run(fake={"objdump_add": line(den_lo + 12, "6e201c00", "eor", "v0.16b, v0.16b, v0.16b")})[0])
    # MS10: the configure refusal, and the two configurations that must configure
    tc = os.path.join(ROOT, "tools", "rpi4-baremetal.toolchain.cmake")
    def conf(tag, *args):
        b = os.path.join(W, "cfg_" + tag)
        r = subprocess.run(["cmake", "-S", os.path.join(ROOT, "src/hal/rpi4"), "-B", b, "-DCMAKE_TOOLCHAIN_FILE=" + tc] + list(args), capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr
    c1, o1 = conf("refuse", "-DAMINDS_SMP=OFF", "-DAMINDS_SIMD_NEON=ON")
    c2, o2 = conf("auto_off", "-DAMINDS_SMP=OFF")
    c3, o3 = conf("auto_on")
    if c1 != 0 and "R0583: AMINDS_SIMD_NEON=ON needs AMINDS_SMP=ON" in o1:
        print("  [PASS] MS10: AMINDS_SIMD_NEON=ON with AMINDS_SMP=OFF is refused at configure, with the message that says what to type")
    else:
        print("  [FAIL] MS10: the refusal did not fire (rc %d)" % c1); rc = 1
    if c2 == 0 and "R0583 simd: OFF" in o2 and c3 == 0 and "R0583 simd: ON" in o3:
        print("  [PASS] MS10 (the other side): AUTO with AMINDS_SMP=OFF configures scalar ('R0583 simd: OFF'), the default configures NEON ('R0583 simd: ON')")
    else:
        print("  [FAIL] MS10 (the other side): rc %d / %d, %r / %r" % (c2, c3, re.findall(r"R0583 simd: \w+", o2), re.findall(r"R0583 simd: \w+", o3))); rc = 1
finally:
    shutil.rmtree(W, ignore_errors=True)
print("=== R0583 scan mutants: %s ===" % ("PASS" if rc == 0 else "FAIL"))
sys.exit(rc)
PY
