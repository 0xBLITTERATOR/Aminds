#!/usr/bin/env bash
#
# check_ks_boot.sh - R0592 B7 (ADR-0097 D5/D6, KS-6.1, KS-8.6, KS-8.7; AT-4's structure row): THE BOOT ORDER WITH THE ROM STEP, read from src/hal/rpi4/main.c in both views of
# AM_EXT_DRIVES (every other conditional left as written), comments and strings blanked first. check_xd_boot.sh (R0571, amended) holds the drives.txt side of the order;
# this script holds the ROM side and the one thing that must never be possible: a machine composed, or a drives.txt read, after a refused ROM.
#   B7a kernel_main's Kickstart block holds exactly one `if (!ks_rom_step(ks_card_stop())) { return; }`, after am_fb_rpi4_init and am_audio_rpi4_init and BEFORE the sinks
#       attach, guest_set_present_log, ks_xd_boot_stop and guest_run_kickstart (a refusal ends the block: KS-8.6).
#   B7b am_storage_read_config is called only in ks_xd_boot_stop, am_storage_read_rom only in ks_rom_step (XD view; and the default view for the ROM reader).
#   B7c ks_xd_boot_stop is called only from kernel_main, after the ROM step (KS-8.7: the drives.txt read follows the ROM's acceptance).
#   B7d guest_set_kickstart_rom is called once, only in ks_rom_step, after the digest, after the known-list check, after the [KSROM] ok line, immediately before `return 1;`
#       - never on a refusal path (the `refuse:` label's text ends in `return 0;` and holds no call that composes or starts the machine).
# Mutants (a scratch copy of src/hal/rpi4/main.c, AMINDS_CHECK_ROOT; each required to fail the row named):
#   K1 the drives.txt read moved BEFORE the ROM step (the spec's fourth mutant)            -> B7a, B7c
#   K2 the refusal no longer returns (the block goes on to the composition)                 -> B7a
#   K3 guest_set_kickstart_rom hoisted before the known-list check                           -> B7d
#   K4 a second configuration read inside ks_rom_step                                        -> B7b
#   K5 the card stop's verdict ignored (ks_rom_step(1))                                      -> B7a
#   K6 the ROM handed to the stage on the refusal path as well                               -> B7d
# Usage: bash check_ks_boot.sh [--mutants]        AMINDS_CHECK_ROOT points it at another tree. Exit 0 iff every row holds (and, with --mutants, every mutant dies).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="${AMINDS_CHECK_ROOT:-$(git -C "${HERE}" rev-parse --show-toplevel)}"
if [ "${1:-}" = "--mutants" ]; then
    exec python3 -I -B "${HERE}/mutate_ks_boot_r0592.py" "${ROOT}" "${HERE}/check_ks_boot.sh"
fi
exec python3 -I -B - "${ROOT}" <<'PY'
import re, sys
ROOT = sys.argv[1]
FAILS = []
def ok(c, row, msg):
    print("  [%s] %s %s" % ("PASS" if c else "FAIL", row, msg))
    if not c: FAILS.append(row)
def read(p):
    try: return open(ROOT + "/" + p, encoding="utf-8").read()
    except OSError: print("  [FAIL] %s not found - refusing to pass vacuously" % p); sys.exit(1)
def view(text, xd):
    """resolve #ifdef/#ifndef AM_EXT_DRIVES (and its #else/#endif) against xd; every other conditional kept as written"""
    out, st = [], []          # st: ("x", active_before, cond) for resolved, ("o",) for others
    act = True
    for l in text.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
        if m:
            kw, rest = m.group(1), m.group(2).split("/*")[0].strip()
            if kw in ("ifdef", "ifndef") and rest == "AM_EXT_DRIVES":
                c = xd if kw == "ifdef" else not xd
                st.append(("x", act, c)); act = act and c; out.append(""); continue
            if kw in ("if", "ifdef", "ifndef"):
                st.append(("o",)); out.append(l if act else ""); continue
            if kw in ("else", "elif"):
                if st and st[-1][0] == "x":
                    if kw == "elif": print("  [FAIL] an #elif inside an AM_EXT_DRIVES conditional"); sys.exit(1)
                    f = st[-1]; act = f[1] and not f[2]; st[-1] = ("x", f[1], not f[2]); out.append(""); continue
                out.append(l if act else ""); continue
            if kw == "endif":
                if not st: print("  [FAIL] unbalanced conditionals"); sys.exit(1)
                f = st.pop()
                if f[0] == "x": act = f[1]; out.append(""); continue
                out.append(l if act else ""); continue
        out.append(l if act else "")
    if st: print("  [FAIL] unbalanced conditionals"); sys.exit(1)
    return "\n".join(out)
def strip(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    return re.sub(r'"(\\.|[^"\\\n])*"', '""', s)
def funcs(code):
    """name -> body text (between its outer braces), for function definitions at depth 0"""
    out, depth, i, n = {}, 0, 0, len(code)
    pat = re.compile(r"^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)
    for m in pat.finditer(code):
        # depth at m.start(): count braces before (cheap but adequate for this file)
        pre = code[:m.start()]
        if pre.count("{") - pre.count("}") != 0: continue
        j = m.end(); d = 1
        while j < n and d:
            if code[j] == "{": d += 1
            elif code[j] == "}": d -= 1
            j += 1
        out.setdefault(m.group(1), code[m.end():j - 1])
    return out
def calls(body, name): return [m.start() for m in re.finditer(r"\b%s\s*\(" % re.escape(name), body)]
def callers(fs, name): return sorted(f for f, b in fs.items() if calls(b, name))


MAIN = read("src/hal/rpi4/main.c")
mx, md = strip(view(MAIN, True)), strip(view(MAIN, False))
FX, FD = funcs(mx), funcs(md)
print("=== R0592 B7: the boot order with the ROM step ===")
FORM = r"if\s*\(\s*!\s*ks_rom_step\s*\(\s*ks_card_stop\s*\(\s*\)\s*\)\s*\)\s*\{\s*return\s*;\s*\}"
for vn, F in (("XD", FX), ("default", FD)):
    km = F.get("kernel_main", "")
    forms = [m.start() for m in re.finditer(FORM, km)]
    allrs = [m.start() for m in re.finditer(r"\bks_rom_step\s*\(", km)]
    ok(len(forms) == 1 and len(allrs) == 1, "B7a", "%s view: kernel_main holds exactly one `if (!ks_rom_step(ks_card_stop())) { return; }`" % vn)
    if len(forms) == 1:
        p = forms[0]
        before = [calls(km, f) for f in ("am_fb_rpi4_init", "am_audio_rpi4_init")]
        after = [calls(km, f) for f in ("guest_set_present_log", "ks_xd_boot_stop", "guest_run_kickstart")]
        sinks = [calls(km, f) for f in ("am_fb_rpi4_sink", "am_audio_rpi4_sink")]   # the other (non-Kickstart) branches of kernel_main attach sinks earlier: the Kickstart block's is the one after p
        okp = all(x and min(x) < p for x in before) and all(x and min(x) > p for x in (after[0], after[2])) and all(not x or min(x) > p for x in (after[1],)) and all(any(y > p for y in x) for x in sinks)
        ok(bool(okp), "B7a", "%s view: after am_fb_rpi4_init and am_audio_rpi4_init, before guest_set_present_log (the sinks attach after it), ks_xd_boot_stop and guest_run_kickstart" % vn)
    else:
        ok(False, "B7a", "%s view: the order cannot be read" % vn)
# B7b
rd_cfg = callers(FX, "am_storage_read_config")
ok(rd_cfg == ["ks_xd_boot_stop"], "B7b", "am_storage_read_config is called only in ks_xd_boot_stop (XD view; got %s)" % rd_cfg)
ok(callers(FD, "am_storage_read_config") == [], "B7b", "... and nowhere in the default view")
ok(callers(FX, "am_storage_read_rom") == ["ks_rom_step"] and callers(FD, "am_storage_read_rom") == ["ks_rom_step"], "B7b", "am_storage_read_rom is called only in ks_rom_step (both views)")
# B7c
ok(callers(FX, "ks_xd_boot_stop") == ["kernel_main"], "B7c", "ks_xd_boot_stop is called only from kernel_main (XD view; got %s)" % callers(FX, "ks_xd_boot_stop"))
kmx = FX.get("kernel_main", ""); fm = [m.start() for m in re.finditer(FORM, kmx)]; xs = calls(kmx, "ks_xd_boot_stop")
ok(len(fm) == 1 and len(xs) == 1 and xs[0] > fm[0], "B7c", "... once, after the ROM step's refusal return (the drives.txt read follows the ROM's acceptance)")
# B7d
callers_set = callers(FX, "guest_set_kickstart_rom")
ok(callers_set == ["ks_rom_step"] and callers(FD, "guest_set_kickstart_rom") == ["ks_rom_step"], "B7d", "guest_set_kickstart_rom is called only in ks_rom_step (got %s)" % callers_set)
for vn, F in (("XD", FX), ("default", FD)):
    rb = F.get("ks_rom_step", "")
    sets = calls(rb, "guest_set_kickstart_rom")
    chk = [m.start() for m in re.finditer(r"\bam_ksrom_check\s*\(", rb)]
    okln = [m.start() for m in re.finditer(r"\buart0_puts\s*\(\s*\"\"\s*\)", rb)]
    lab = rb.find("refuse:")
    tail_ok = re.search(r"guest_set_kickstart_rom\s*\([^;]*\)\s*;\s*return\s+1\s*;\s*refuse\s*:", rb) is not None
    ok(len(sets) == 1 and chk and sets[0] > max(chk) and lab > sets[0] and tail_ok, "B7d", "%s view: once, after the last known-list check, immediately before `return 1;` and the refuse: label" % vn)
    ref = rb[lab:] if lab >= 0 else ""
    ok(lab >= 0 and re.search(r"return\s+0\s*;\s*$", ref.strip()) is not None and not calls(ref, "guest_set_kickstart_rom") and not calls(ref, "guest_run_kickstart")
       and not calls(ref, "am_storage_read_config") and not calls(ref, "ks_xd_boot_stop"), "B7d", "%s view: the refuse: text ends in `return 0;` and starts nothing" % vn)
print("check_ks_boot: %s" % ("PASS" if not FAILS else "FAIL (%s)" % ", ".join(sorted(set(FAILS)))))
sys.exit(1 if FAILS else 0)
PY
