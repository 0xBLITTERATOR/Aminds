#!/usr/bin/env python3
"""R0590 Gate 3 - AT-6a/b/c, AT-9, G6, G7: THE IMAGES AND THE DELIVERY, checked on the built folders (not part of verify: it needs the five images, the ROM and the diskettes, read in place).

  python3 -I -B check_images_r0590.py --out <images dir> --build <out.build dir> --commit <C*> [--shipped <kernel8-r0591-shipped.img>] [--repo <repo>] [--base d2d78f5c...]

What it checks, each line PASS or FAIL (a finding is printed, never hidden):
  A  the five folders kernel8-r0590-{f-sota,h-sota,u-sota,u-capricorn,u-wb13}: the .img, config.txt, SHA256SUMS; `sha256sum -c` in each and at the top (G7); the delivered .img byte-equal to the built
     one (kernel8.img of the build tree, or the U builder's copy) (G7)
  B  config.txt: the source src/hal/rpi4/config.txt AT C* with only the kernel= line changed (kernel=<folder>.img), arm_boost=1 present, one Italian comment line first
  C  the banners compiled into each image: F exactly "r0590-f [shipped configuration, State of the Art]"; H name r0590-h with board-hash=on and id=C*; each U exactly the shipped configuration
     plus " unpaced=on" with its diskette (the K reader's UNPACED_CFG) under r0590-u-<title>
  D  the delivery guard (check_not_shipped_r0589.sh): exit 0 on F and H, exit 1 (HIT, REFUSED) on each U (AT-6a, AT-6b) and exit 0 on the shipped image, read only (AT-6c)
  E  src/ identical to the base commit (d2d78f5c, R0591 FROZEN): git diff base..C* -- src is empty
  F  the byte and function comparisons (AT-9, G6): U against U, F against U-sota, F against the shipped kernel. The diskettes are NOT inside the images (the machine loads the named .adf from the SD
     card at run time: am_disk_io_load(AM_KS_DISK_IMAGE)), so a different diskette changes only the image name, the banner and the diskette-name string; but those strings move every address
     behind them, so `cmp -l` lists more than the strings (layout). Printed as [FINDING] with the count and first offsets, never hidden; the evidence that the MACHINE is the same is the normalised
     function diff of the ELFs (check_elf_r0589.at2b: addresses normalised), printed beside it. The shipped ELF is optional (--shipped-elf): without it the F-against-shipped function diff is not run.
"""
import hashlib, importlib.util, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
K_PATH = os.path.join(HERE, "..", "..", "..", "R0589_Unpaced_Capacity", "tests", "target", "read_k_unpaced_r0589.py")
GUARD = os.path.join(HERE, "..", "..", "..", "R0589_Unpaced_Capacity", "tests", "target", "check_not_shipped_r0589.sh")
ADF_DIR = "/home/francesco/Amiga_Floppy"
DISKS = {"sota": "State of the Art (Spaceballs).adf", "capricorn": "Capricorn One (Cydonia).adf", "wb13": "Wb13_1.adf"}
FOLDERS = ["kernel8-r0590-f-sota", "kernel8-r0590-h-sota", "kernel8-r0590-u-sota", "kernel8-r0590-u-capricorn", "kernel8-r0590-u-wb13"]
BANNER = re.compile(rb"=== Aminds IMAGE: [^\]]*\] ===")
spec = importlib.util.spec_from_file_location("k", K_PATH)
K = importlib.util.module_from_spec(spec)
spec.loader.exec_module(K)
ok_all = True


def line(good, text):
    global ok_all
    ok_all &= bool(good)
    print("  [%s] %s" % ("PASS" if good else "FAIL", text))


def sha(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()


def sh(cmd, cwd=None):
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=cwd)
    return r.returncode, (r.stdout + r.stderr)


def banner_of(img):
    m = BANNER.search(open(img, "rb").read())
    return m.group(0).replace(b"\0", b"").decode("latin-1") if m else None


def diffs(a, b):
    n = min(len(a), len(b))
    out = []
    # a fast byte comparison: compare 4 KiB blocks first
    for off in range(0, n, 4096):
        if a[off:off + 4096] != b[off:off + 4096]:
            for i in range(off, min(off + 4096, n)):
                if a[i] != b[i]:
                    out.append(i)
    return out, len(a) - len(b)


def main(args):
    g = lambda k, d=None: args[args.index(k) + 1] if k in args else d
    out, build, C = g("--out"), g("--build"), g("--commit")
    shipped, repo, base = g("--shipped", "/home/francesco/aminds-target-images/kernel8-r0591-shipped/kernel8-r0591-shipped.img"), g("--repo", os.getcwd()), g("--base", "d2d78f5c")
    if not (out and build and C):
        print(__doc__)
        return 4
    print("=== R0590 check_images_r0590: %s at commit %s ===" % (out, C[:12]))
    img = {f: os.path.join(out, f, f + ".img") for f in FOLDERS}
    # A
    for f in FOLDERS:
        d = os.path.join(out, f)
        have = all(os.path.isfile(os.path.join(d, x)) for x in (f + ".img", "config.txt", "SHA256SUMS"))
        r, o = sh(["sha256sum", "-c", "--quiet", "SHA256SUMS"], cwd=d) if have else (1, "missing")
        line(have and r == 0, "A %s: .img, config.txt, SHA256SUMS present; sha256sum -c in place OK (G7)" % f)
    r, o = sh(["sha256sum", "-c", "--quiet", "SHA256SUMS"], cwd=out)
    line(r == 0, "A the top-level SHA256SUMS (relative names): sha256sum -c OK")
    built = {FOLDERS[0]: os.path.join(build, "build-r0590-f-sota", "kernel8.img"), FOLDERS[1]: os.path.join(build, "build-r0590-h-sota", "kernel8.img")}
    for t in ("sota", "capricorn", "wb13"):
        built["kernel8-r0590-u-" + t] = os.path.join(build, "u", "r0590-u-" + t, "kernel8-r0590-u-" + t + ".img")
    for f in FOLDERS:
        line(os.path.isfile(built[f]) and sha(built[f]) == sha(img[f]), "A %s: the delivered file is byte-equal to the build tree's (G7: sha256 %s)" % (f, sha(img[f])))
    # B
    rc, src_cfg = sh(["git", "-C", repo, "show", "%s:src/hal/rpi4/config.txt" % C])
    for f in FOLDERS:
        c = open(os.path.join(out, f, "config.txt")).read().split("\n")
        body = "\n".join(c[1:])
        want = re.sub(r"(?m)^kernel=kernel8\.img$", "kernel=%s.img" % f, src_cfg)
        line(rc == 0 and body == want and c[0].startswith("# R0590 riga") and body.count("\nkernel=") + (1 if body.startswith("kernel=") else 0) == 1 and "\narm_boost=1\n" in body,
             "B %s/config.txt: the source config.txt at C* with only kernel= changed to %s.img, arm_boost=1 kept, first line an Italian comment; sha256 %s" % (f, f, sha(os.path.join(out, f, "config.txt"))))
    # C
    f_want = "=== Aminds IMAGE: r0590-f [%s] ===" % K.SHIPPED_CFG.format(disk=DISKS["sota"])
    b = banner_of(img[FOLDERS[0]])
    line(b == f_want, "C F banner is exactly the shipped configuration with State of the Art: %s" % b)
    bh = banner_of(img[FOLDERS[1]])
    line(bh is not None and bh.startswith("=== Aminds IMAGE: r0590-h [") and "board-hash=on" in bh and ("id=%s" % C) in bh and "disk=%s" % DISKS["sota"] in bh and "flip-core=on" not in bh,
         "C H banner: r0590-h, State of the Art, board-hash=on id=%s (the commit C*, the exporters' id), no flip core: %s" % (C[:12], bh))
    for t in ("sota", "capricorn", "wb13"):
        bu = banner_of(img["kernel8-r0590-u-" + t])
        want = "=== Aminds IMAGE: r0590-u-%s [%s] ===" % (t, K.UNPACED_CFG.format(disk=DISKS[t]))
        line(bu == want, "C U-%s banner: the shipped configuration plus unpaced=on with %s" % (t, DISKS[t]))
    # D
    for f in FOLDERS:
        r, o = sh(["bash", GUARD, img[f]])
        want = 1 if "-u-" in f else 0
        line(r == want, "D %s: check_not_shipped_r0589.sh exit %d (want %d): %s" % (f, r, want, o.strip().split("\n")[-1][:140]))
    if os.path.isfile(shipped):
        r, o = sh(["bash", GUARD, shipped])
        line(r == 0, "D the shipped image (read only): exit %d: %s" % (r, o.strip()[:150]))
    else:
        line(False, "D the shipped image %s is not present" % shipped)
    # E
    r, o = sh(["git", "-C", repo, "diff", "--stat", base, C, "--", "src"])
    line(r == 0 and o.strip() == "", "E src/ at C* is identical to %s (no machine, HAL or config change): git diff --stat is %s" % (base, "empty" if not o.strip() else o.strip()[:100]))
    # F
    data = {f: open(img[f], "rb").read() for f in FOLDERS}
    sh_data = open(shipped, "rb").read() if os.path.isfile(shipped) else None
    host = os.path.join(HERE, "..", "..", "..", "R0589_Unpaced_Capacity", "tests", "host", "check_elf_r0589.py")
    spec2 = importlib.util.spec_from_file_location("elf", host)
    E = importlib.util.module_from_spec(spec2)
    spec2.loader.exec_module(E)
    od = g("--objdump", os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/aarch64-none-elf-objdump"))
    elfs = {"f-sota": os.path.join(build, "build-r0590-f-sota", "aminds_rpi4_boot.elf"), "h-sota": os.path.join(build, "build-r0590-h-sota", "aminds_rpi4_boot.elf")}
    for t in ("sota", "capricorn", "wb13"):
        elfs["u-" + t] = os.path.join(build, "u", "r0590-u-" + t, "aminds_rpi4_boot.elf")
    sel = g("--shipped-elf")
    if sel:
        elfs["shipped"] = sel
    dis = {k: E.dis(v, od) for k, v in elfs.items() if os.path.isfile(v)}
    pairs = [("u-sota", "u-capricorn"), ("u-sota", "u-wb13"), ("u-capricorn", "u-wb13"), ("f-sota", "u-sota"), ("f-sota", "shipped")]
    for x, y in pairs:
        a = data["kernel8-r0590-" + x] if x != "shipped" else sh_data
        bb = data["kernel8-r0590-" + y] if y != "shipped" else sh_data
        if a is None or bb is None:
            print("  [INFO] F %s against %s: not compared (a file is absent)" % (x, y))
            continue
        da, dl = diffs(a, bb)
        banners = [(m.start(), m.end()) for img_ in (a, bb) for m in BANNER.finditer(img_)]
        nb = sum(1 for o in da if any(s0 <= o < e0 for s0, e0 in banners))
        other = [o for o in da if not any(s0 <= o < e0 for s0, e0 in banners)]
        print("  [FINDING] F %s against %s (cmp -l): sizes %d / %d (delta %d); %d differing bytes: %d inside the banner strings, %d elsewhere (image name, diskette-name string and the layout they move)%s" % (
            x, y, len(a), len(bb), dl, len(da), nb, len(other), (" (first offsets %s)" % ",".join(hex(o) for o in other[:10])) if other else ""))
        if x in dis and y in dis:
            on, off = dis[y], dis[x]
            names = sorted(set(on) | set(off))
            diff = [f for f in names if f in on and f in off and E.norm(on[f]) != E.norm(off[f])]
            only_on = [f for f in names if f in on and f not in off]
            only_off = [f for f in names if f in off and f not in on]
            print("  [INFO] F %s against %s (ELF, addresses normalised, AT-2b's tool): %d functions compared; differing: %s; only in %s: %s; only in %s: %s" % (
                x, y, len(names), diff or "none", y, only_on or "none", x, only_off or "none"))
        else:
            print("  [INFO] F %s against %s: the function diff needs both ELFs (--shipped-elf for the shipped one)" % (x, y))
    print("check_images_r0590: %s (the [FINDING] lines are recorded in the Gate 3 record, not hidden)" % ("ALL CHECKS PASS" if ok_all else "A CHECK FAILED"))
    return 0 if ok_all else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
