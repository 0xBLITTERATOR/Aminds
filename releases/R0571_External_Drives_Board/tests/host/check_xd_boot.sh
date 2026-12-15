#!/usr/bin/env bash
#
# check_xd_boot.sh - R0571 T-BOOT (ADR-0092 D3, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; specs/external_drives_board.txt
# 13.3, 3.1-3.4, 11.8): THE BOOT ORDER O1, read from the source in two views of AM_EXT_DRIVES - the XD view (defined) and the default view
# (undefined) - every other conditional left as written (both branches seen). Comments and strings are blanked first.
#   B1 (XD view) ks_xd_boot_stop is called exactly once, from kernel_main's Kickstart block: after am_fb_rpi4_init and am_audio_rpi4_init,
#      before guest_set_present_log and guest_run_kickstart; in the default view it is neither defined nor called.
#   [B2 is B2a and B2b since R0592, ADR-0097 KS-6.1: see the rows.] B2 (XD view) inside ks_xd_boot_stop: the four mailbox read-backs, then the as-found dump, then am_sd_rpi4_init, then the configuration's
#      read (am_storage_read_config), its parse, then guest_set_machine_profile.
#   B3 guest.c: in the XD view guest_run_kickstart composes with am_machine_init_with_profile(m, g_ks_profile != NULL ? g_ks_profile :
#      &am_machine_profile_a500_pal) and makes no am_machine_init(m); in the default view the reverse; g_ks_profile is written only by
#      guest_set_machine_profile, and that function sets nothing else.
#   B4 ks_storage_load's first part (the read-backs, the dump, am_sd_rpi4_init) is ABSENT in the XD view and PRESENT, in that order, in
#      the default view; in the XD view the stop's start time is its first statement and a failed boot-stop init returns at once.
#   B5 every power-on insert lies in ks_on_start's path (between the reset and the first step): am_disk_io_insert( only in ks_storage_load,
#      ks_xd_poweron and ks_swap_boundary (the swap's); ks_xd_poweron called only from ks_storage_load; ks_storage_load only from
#      ks_on_start; in ks_on_start the load precedes gov_prime and fc_start.
#   B6 fc_start follows every mailbox call (M4's order for the new caller): fc_start( is called only from ks_on_start, which runs inside
#      guest_run_kickstart after the composition, and the boot stop is called before guest_run_kickstart.
# AMINDS_CHECK_ROOT points it at another tree (a mutated scratch copy). Exit 0 iff every row holds.
set -u
ROOT="${AMINDS_CHECK_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)}"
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

MAIN = read("src/hal/rpi4/main.c"); GUEST = read("src/hal/rpi4/guest.c")
mx, md = strip(view(MAIN, True)), strip(view(MAIN, False))
gx, gd = strip(view(GUEST, True)), strip(view(GUEST, False))
FX, FD, GX, GD = funcs(mx), funcs(md), funcs(gx), funcs(gd)
print("=== R0571 T-BOOT: the boot order O1 (spec 13.3) ===")

# B1
km = FX.get("kernel_main", "")
c = calls(km, "ks_xd_boot_stop")
fb = calls(km, "am_fb_rpi4_init"); au = calls(km, "am_audio_rpi4_init"); pl = calls(km, "guest_set_present_log"); rk = calls(km, "guest_run_kickstart")
alls = sum(len(calls(b, "ks_xd_boot_stop")) for b in FX.values())
okb1 = len(c) == 1 and alls == 1 and fb and au and pl and rk
rs_ = calls(km, "ks_rom_step")   # [Amended by ADR-0097 (R0592), RATIFIED 2026-12-15, KS-6.1: B1's order gains the ROM step - the drives.txt read comes AFTER ks_rom_step (and so after ks_card_stop, its argument)]
okb1 = okb1 and len(rs_) == 1 and rs_[0] < c[0] and re.search(r"if\s*\(\s*!\s*ks_rom_step\s*\(\s*ks_card_stop\s*\(\s*\)\s*\)\s*\)\s*\{\s*return\s*;\s*\}", km) is not None and len(calls(km, "ks_card_stop")) == 1
if okb1:
    p = c[0]
    okb1 = max(x for x in fb if x < p) < p if [x for x in fb if x < p] else False
    okb1 = okb1 and bool([x for x in au if x < p]) and bool([x for x in pl if x > p]) and bool([x for x in rk if x > p])
    nxt = min([x for x in rk if x > p] or [10**9])
    okb1 = okb1 and all(not (p < x < nxt) for x in calls(km, "am_machine_init"))
ok(okb1, "B1", "ks_xd_boot_stop called once, from kernel_main, after am_fb_rpi4_init and am_audio_rpi4_init, before guest_set_present_log and guest_run_kickstart (XD view)")
ok("ks_xd_boot_stop" not in FD and not re.search(r"\bks_xd_boot_stop\b", md), "B1", "the default view neither defines nor calls the boot stop")
# B2 [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15, KS-6.1: B2 splits in two. B2a: the card stop (ks_card_stop, in every Kickstart image, both views) holds the
#  read-backs, the dump and am_sd_rpi4_init, once each, in that order. B2b: the boot stop (ks_xd_boot_stop, XD view) holds the configuration's read, its parse and the setter, once
#  each, in that order, and touches neither the mailbox nor the card's initialisation any more.]
order_a = ["am_fb_rpi4_query_firmware_revision", "am_fb_rpi4_query_clock_rate", "am_fb_rpi4_query_clock_rate_measured", "am_fb_rpi4_query_power_state",
           "am_sd_rpi4_read_as_found", "am_sd_rpi4_init"]
for vw, fs_ in (("XD", FX), ("default", FD)):
    cs = fs_.get("ks_card_stop", "")
    pa = [calls(cs, f) for f in order_a]
    ok(all(len(p) == 1 for p in pa) and all(pa[i][0] < pa[i + 1][0] for i in range(len(pa) - 1)), "B2a", "in the card stop (%s view): the read-backs, the dump, am_sd_rpi4_init - once each, in that order" % vw)
bs = FX.get("ks_xd_boot_stop", "")
order_b = ["am_storage_read_config", "am_xd_config_parse", "guest_set_machine_profile"]
pos = [calls(bs, f) for f in order_b]
okb2 = all(len(p) == 1 for p in pos) and all(pos[i][0] < pos[i + 1][0] for i in range(len(pos) - 1)) and not any(calls(bs, f) for f in order_a)
ok(okb2, "B2b", "in the boot stop: the configuration's read, its parse, the setter - once each, in that order, and none of the card stop's calls")
# B3
rkx, rkd = GX.get("guest_run_kickstart", ""), GD.get("guest_run_kickstart", "")
compx = re.search(r"\bam_machine_init_with_profile\s*\(\s*m\s*,\s*g_ks_profile\s*!=\s*NULL\s*\?\s*g_ks_profile\s*:\s*&am_machine_profile_a500_pal\s*\)", rkx)
ok(bool(compx) and not calls(rkx, "am_machine_init"), "B3", "guest.c XD view: guest_run_kickstart composes with the set profile, no am_machine_init(m)")
ok(bool(re.search(r"\bam_machine_init\s*\(\s*m\s*\)", rkd)) and not calls(rkd, "am_machine_init_with_profile") and "g_ks_profile" not in gd, "B3",
   "guest.c default view: today's am_machine_init(m), no profile word")
wr = [f for f, b in GX.items() if re.search(r"\bg_ks_profile\s*=[^=]", b)]
setter = GX.get("guest_set_machine_profile", "")
ok(wr == ["guest_set_machine_profile"] and re.fullmatch(r"\s*g_ks_profile\s*=\s*p\s*;\s*", setter or "x") is not None, "B3",
   "g_ks_profile is written only by guest_set_machine_profile, which sets nothing else")
# B4
slx, sld = FX.get("ks_storage_load", ""), FD.get("ks_storage_load", "")
first = ["am_fb_rpi4_query_firmware_revision", "am_sd_rpi4_read_as_found", "am_sd_rpi4_init"]
ok(all(not calls(slx, f) for f in first), "B4", "ks_storage_load's first part (read-backs, dump, am_sd_rpi4_init) is absent in the XD view")
pd = [calls(sld, f) for f in first]
ok(all(not calls(sld, f) for f in first), "B4", "... and, since R0592 (ADR-0097 KS-6.1, RATIFIED 2026-12-15: ks_card_stop holds it in every image), absent in the default view too")
m4 = re.match(r"\s*uint64_t\s+stop_start_us\s*;", slx)
stmts = re.sub(r"^\s*(?:[\w\*]+\s+)+\w+(?:\[[^\]]*\])?\s*(?:=[^;]*)?;", "", slx, flags=re.M)
fst = re.search(r"\bstop_start_us\s*=\s*ks_now_us\s*\(\s*NULL\s*\)\s*;\s*if\s*\(\s*!\s*g_xd_sd_ok\s*\)\s*\{\s*return\s*;\s*\}", slx)
ok(bool(m4) and bool(fst) and slx.find("stop_start_us = ks_now_us") < min([slx.find(x) for x in ("am_disk_io_init", "ks_catalogue_boot") if x in slx] or [10**9]),
   "B4", "XD view: the stop's time is taken at the first remaining statement, and a failed boot-stop init returns at once")
# B5
ins = {f: len(calls(b, "am_disk_io_insert")) for f, b in FX.items() if calls(b, "am_disk_io_insert")}
ok(set(ins) == {"ks_storage_load", "ks_xd_poweron", "ks_swap_boundary"}, "B5", "am_disk_io_insert( only in ks_storage_load, ks_xd_poweron and ks_swap_boundary (got %s)" % sorted(ins))
ok(callers(FX, "ks_xd_poweron") == ["ks_storage_load"], "B5", "ks_xd_poweron called only from ks_storage_load (got %s)" % callers(FX, "ks_xd_poweron"))
ok(callers(FX, "ks_storage_load") == ["ks_on_start"] and callers(FD, "ks_storage_load") == ["ks_on_start"], "B5", "ks_storage_load called only from ks_on_start (both views)")
ons = FX.get("ks_on_start", "")
lp, gp = calls(ons, "ks_storage_load"), calls(ons, "gov_prime")
ok(len(lp) == 1 and gp and lp[0] < min(gp) and all(lp[0] < x for x in calls(ons, "fc_start")), "B5", "in ks_on_start the load precedes gov_prime and fc_start")
gr = GX.get("guest_run_kickstart", "")
cp = [m.start() for m in re.finditer(r"\bam_machine_init_with_profile\s*\(", gr)]; rs = calls(gr, "am_machine_reset"); on = [m.start() for m in re.finditer(r"\bon_start\s*\(", gr)]
ok(bool(cp) and bool(rs) and bool(on) and cp[0] < min(rs) < min(on), "B5", "guest_run_kickstart: the composition, then the reset, then on_start (the inserts' window)")
# B6
ok(callers(FX, "fc_start") in ([], ["ks_on_start"]) and callers(FD, "fc_start") in ([], ["ks_on_start"]), "B6", "fc_start( called only from ks_on_start (both views)")
ok(okb1, "B6", "the boot stop's mailbox calls precede guest_run_kickstart, inside which ks_on_start runs fc_start (M4)")
print("check_xd_boot: %s" % ("PASS" if not FAILS else "FAIL (%s)" % ", ".join(FAILS)))
sys.exit(1 if FAILS else 0)
PY
