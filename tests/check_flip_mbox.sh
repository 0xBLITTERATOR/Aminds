#!/usr/bin/env bash
#
# check_flip_mbox.sh - R0546 (ADR-0084 D3, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
# specs/flip_core.md 4.4; Gate 2 attempt 5 C-B4) - THE PROPERTY MAILBOX HAS ONE OWNER AFTER THE HANDOVER: the closed-world check, read from the
# sources of src/hal/rpi4 (no toolchain). The files are read in CONFIGURATION VIEWS: every conditional naming an AM_CORES* macro or
# AMINDS_VSYNC_ALIGN is resolved against the view's macro set by a fail-closed evaluator (#ifdef/#ifndef/#if/#elif/#else, defined(), !, &&, ||,
# parentheses; anything else dies), every other directive and line is kept (both branches: the check is conservative). Views:
#   U  the union (no conditional resolved)        - M1, M2: the public mailbox API and its callers, the closed world of PROTO P2
#   F  AM_CORES, AM_CORES_FLIP, AM_CORES_FLIP_CUT  - the flip-core shipped image of the freeze (C-B4: M8 is evaluated HERE)
#   M  AM_CORES, AM_CORES_FLIP                     - the cut-off flip image (the measurement image M, the diagnostic G)
#   CAL AM_CORES_FLIP, AM_CORES_FLIP_CAL           - the calibration image
#   (AMINDS_VSYNC_ALIGN is undefined in F, M and CAL: refusal (16))
# Rows:
#   M1 the functions of am_fb_rpi4.c that reach mbox_call, as a public API, are exactly PROTO P2's nine (the flip core's accessors reach none)
#      [Amended by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (D1 a) (Recommended)"), D6.7 and its Amends row 1 (ADR-0084 D3.5);
#       releases/R0567_USB_Board_Probe/specs/usb_probe.md 10.3: TEN - P2's nine and R0567's am_fb_rpi4_probe_property, compiled only with
#       AM_USB_PROBE, which no view resolves (it is visible in every view, as every other probe line is). M2's list gains usbp_prop, its one
#       caller (usb_probe.c's board branch); M3's BOOT gains usbp_prop, an init-time caller (M9 (c)-(d) prove it); a new row M9 holds the order
#       and the confinement; the self-test gains four mutants (K9a-K9d). The text of the rows below is not removed.]
#   M2 outside am_fb_rpi4.c their callers are exactly P2's: gov_present_gated, kernel_main, ks_on_status, ks_storage_load, print_health,
#      print_pmu_reading, vs_calibrate, vs_flip_now, vs_poll (an added caller fails)
#   M3 in F, M and CAL: the run-phase callers (all but kernel_main, ks_storage_load, print_health, print_pmu_reading) are among gov_present_gated
#      and ks_on_status; there, the flip (am_fb_rpi4_flip) and the health query (am_fb_rpi4_query_health) are each inside a block opened by
#      `if (!g_fc_active) {` and the vsync tag (am_fb_rpi4_set_vsync_once) is called from none of them; vs_flip_now's and vs_poll's definitions and
#      their call sites (gov_field_at, ks_drain) are absent from the view, and in the source each sits under #ifndef AM_CORES_FLIP; vs_calibrate
#      is inside #ifdef AMINDS_VSYNC_ALIGN; src/hal/rpi4/CMakeLists.txt's global compile options hold -Wall -Wextra -Werror
#      [Amended by ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23, Gate 2 B-2: BOOT gains usbp_prop. The views F, M and CAL resolve only AM_CORES*
#       and AMINDS_VSYNC_ALIGN, so the probe's usbp_prop is visible in them and, outside BOOT, would read as a run-phase caller; it is an
#       init-time caller, which M9 (c)-(d) prove.]
#   M4 in F and M: ks_on_start calls fc_start after ks_storage_load and after every other call that reaches the mailbox, in the #else branch of
#      #ifdef AMINDS_VSYNC_ALIGN where vs_calibrate stood
#   M5 in F, M and CAL: mbox_call's first statement tests g_fb_mbox_closed
#   M6 in M and CAL: kernel_main assigns g_flip_ctx.shared exactly once, `g_flip_ctx.shared = (uint64_t)(uintptr_t)&g_flip_shared;`, before its
#      one smp_rpi4_release_all() (the Kickstart path and the calibration path share that site)
#   M7 in F and M: in fc_start, `g_fc_active = 1;` precedes `g_fb_mbox_closed = 1;`, which precedes the release-store of ctl.start
#   [Amended by R0568 (ADR-0090 Amends row 5, RATIFIED by Francesco 2026-11-23; spec revision 5, 10.3), 2026-11-24, PART 1: M2's list and M3's
#    BOOT gain usb0_prop (usb_boot.c, the USB host's one binding, an init-time caller); M9 (b) reads both callers. M9 (a), (c)-(f) for the
#    USB-host image and the selftest's K9f-K9h follow with main.c's and am_fb_rpi4's hunks (R0568 Gate 3, next step).]
#   [Amended by R0568 (spec revision 5, 10.3), 2026-11-24, PART 2: R0568 widens am_fb_rpi4_probe_property's #ifdef AM_USB_PROBE to
#    `#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)`, a directive naming an AM_CORES* macro, which the views resolve. AM_USB_PROBE stays
#    visible in every view as R0567 had it (no view resolves it): it is in each view's macro set, so the widened directive reads true in F, M and
#    CAL exactly as `#ifdef AM_USB_PROBE` did, and M1 is unchanged. M3 also reads the USB-host view (F plus AM_CORES_USB). M9, each clause
#    read for both images: (a) the definition and the declaration lie inside the widened directive; (c) and (d) also for usb_boot_run (once,
#    from kernel_main, under #ifdef AM_CORES_USB, after the release and before marker 5, before am_machine_init); (e) also for usb_boot.c:
#    every function other than usb_boot_run, usb0_prop, usb0_status_field and usb0_after_status is static [usb0_after_status: G3-F1 a's call
#    site, the Gate 3 reading G3-F5 for his confirmation, spec 10.3], and usb0_prop is named in no file but usb_boot.c and its one declaration
#    in usb_boot.h; (f) new: usb0_status_field and usb0_after_status reach no mailbox function (their call graph in the source names none of
#    M1's API, mbox_call, usbp_prop or usb0_prop). The selftest's K9c anchor is re-cut to the widened directive (it must still fail M9 (a)),
#    and K9f (a run-phase function calls usb0_prop: M9 (e)), K9g (usb0_status_field calls am_fb_rpi4_probe_property: M9 (f) and M2) and K9h
#    (usb_boot_run called after marker 5: M9 (c)) are added. The text above is not removed.]
#   M9 [R0567, ADR-0089 D6.7; spec 10.3, Gate 2 C-10, C-21, N-10] over src/hal/rpi4/*.c AND *.h (the set this check reads; the host tests
#      under releases/R0567_USB_Board_Probe/tests/host/ are outside it): (a) am_fb_rpi4_probe_property's definition and declaration each lie
#      inside #ifdef AM_USB_PROBE; (b) its only caller is usb_probe.c's usbp_prop; (c) usb_probe_run is called exactly once, from kernel_main,
#      under #ifdef AM_USB_PROBE, after `smp_rpi4_release_all();` and before `marker("5`; (d) that call precedes am_machine_init (and so every
#      Kickstart-stage call: fc_start is reached only from ks_on_start, M4); (e) THE CHAIN CLOSED: every function defined in usb_probe.c other
#      than usb_probe_run and usbp_prop is static, and usbp_prop is named in no file of the set but usb_probe.c and its one declaration in
#      usb_probe_hw.h - so the only way into usbp_prop from the image is through usb_probe_run
#   M8 (C-B4) in F: am_fb_rpi4_set_cut_hook has exactly one call site, in fc_start, after `g_fc_active = 1;` (never where g_fb_sink is made), and
#      ks_cut begins `if (!g_fc_active) return;`; in M and CAL: no call site and no ks_cut. GATE 3 PART A: while src/hal/rpi4/CMakeLists.txt
#      refuses AMINDS_FLIP_CUT ("is refused in Gate 3 part A") the cut is not built and F's expected count is ZERO (said on the line, PENDING);
#      once the placeholder is gone the count must be exactly one. [Gate 3 part B (B2): the placeholder is gone and the cut is built; F's count is
#      one, and the part A mutant "the placeholder removed with no cut built" is replaced by "the hook's call removed from fc_start" and "ks_cut
#      without its guard".]
#   --selftest   the mutants of SPEC 4.4, each in a scratch copy of the sources: the cut hook installed where g_fb_sink is made; a new caller; M4's
#                order swapped; the guard removed; vs_poll left under the flip; the descriptor filled after the release; the flip called without
#                the g_fc_active test; g_fb_mbox_closed set first; the hook's call removed from fc_start; ks_cut without its guard (part B);
#                each must fail its own row; [R0567] K9a usb_probe_run called after marker 5 (M9), K9b a new main.c function zz_probe_caller calling
#                am_fb_rpi4_probe_property (M2, M9 (b)), K9c am_fb_rpi4_probe_property outside #ifdef AM_USB_PROBE (M9), K9d the run-phase
#                ks_on_status calling usbp_prop (M9 (e) alone: M3 cannot, usbp_prop being in BOOT)
#                (other rows it also fails are named).
# Usage: bash tests/check_flip_mbox.sh [--selftest]     exit 0 iff every row (and, with --selftest, every mutant) behaves. Not in `verify`. [R0546 Gate 5: --selftest registered in `verify` at the freeze.]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SELF=0; [ "${1:-}" = "--selftest" ] && SELF=1
exec python3 -I -B - "${ROOT}" "${SELF}" <<'PY'
import os, re, sys, shutil, tempfile
ROOT, SELF = sys.argv[1], sys.argv[2] == "1"
VIEWS = {"F": {"AM_CORES", "AM_CORES_FLIP", "AM_CORES_FLIP_CUT"}, "M": {"AM_CORES", "AM_CORES_FLIP"}, "CAL": {"AM_CORES_FLIP", "AM_CORES_FLIP_CAL"}}
# [R0568, spec 10.3: AM_USB_PROBE visible in every view (as before the widening), and the USB-host view]
for _v in VIEWS.values(): _v.add("AM_USB_PROBE")
VIEWS["USB"] = {"AM_CORES", "AM_CORES_FLIP", "AM_CORES_FLIP_CUT", "AM_CORES_USB"}
RESOLVED = re.compile(r"(?:^|[^A-Za-z0-9_])(AM_CORES\w*|AMINDS_VSYNC_ALIGN)\b")
P2_API = ["am_fb_rpi4_flip", "am_fb_rpi4_init", "am_fb_rpi4_query_clock_rate", "am_fb_rpi4_query_clock_rate_measured", "am_fb_rpi4_query_dma_mask",
          "am_fb_rpi4_query_firmware_revision", "am_fb_rpi4_query_health", "am_fb_rpi4_query_power_state", "am_fb_rpi4_set_vsync_once",
          "am_fb_rpi4_probe_property",   # [R0567, ADR-0089 D6.7: the tenth, the probe's one-word property call]
          "am_fb_rpi4_stop_screen"]   # [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15, KS-8.3: the eleventh, the stop screen of a refused ROM (AMINDS_KICKSTART images only); its one caller is ks_rom_step]
P2_CALLERS = ["gov_present_gated", "kernel_main", "ks_on_status", "print_health", "print_pmu_reading", "vs_calibrate", "vs_flip_now", "vs_poll",
              "usbp_prop",   # [R0567: the probe's one mailbox binding, usb_probe.c's board branch]
              "ks_card_stop", "ks_rom_step",   # [Amended by ADR-0097 (R0592), RATIFIED 2026-12-15, KS-4: the card's boot stop (R0571's ks_xd_boot_stop's first half, moved: the mailbox reads of the SD clocks) and the ROM step (the stop screen); both before the composition, in every Kickstart image. ks_storage_load and ks_xd_boot_stop no longer reach the mailbox.]
              "usb0_prop"]   # [R0568, ADR-0090 Amends row 5, spec 10.3: the USB host's one binding, usb_boot.c's board branch]
BOOT = {"kernel_main", "ks_card_stop", "ks_rom_step", "ks_storage_load", "print_health", "print_pmu_reading", "usbp_prop",   # [R0567, Gate 2 B-2: usbp_prop is an init-time caller, M9]
        "ks_xd_boot_stop",   # [R0571, ADR-0092 D3.5: an init-time caller on core 0, reached only from kernel_main's Kickstart block before guest_run_kickstart]
        "usb0_prop"}   # [R0568, spec 10.3: usb0_prop is an init-time caller (usb_boot_run's B6), as usbp_prop is]

class Die(Exception): pass

def evaluate(kw, rest, macros):
    e = re.sub(r"//.*$", "", rest); e = re.sub(r"/\*.*?\*/", "", e).strip()
    if kw in ("ifdef", "ifndef"):
        if not re.fullmatch(r"\w+", e): raise Die("'#%s %s' is not a single macro" % (kw, rest.strip()))
        d = e in macros
        return d if kw == "ifdef" else not d
    e = re.sub(r"\bdefined\s*\(\s*(\w+)\s*\)|\bdefined\s+(\w+)", lambda m: " 1 " if (m.group(1) or m.group(2)) in macros else " 0 ", e)
    if not re.fullmatch(r"[01\s!&|()]*", e): raise Die("cannot evaluate '#%s %s' (only defined(), !, &&, || and parentheses)" % (kw, rest.strip()))
    return bool(eval(e.replace("&&", " and ").replace("||", " or ").replace("!", " not ")))

def view(text, macros):
    """resolve the AM_CORES* / AMINDS_VSYNC_ALIGN conditionals against `macros` (None: the union, nothing resolved)"""
    if macros is None: return text
    out, st, act = [], [], True
    for l in text.split("\n"):
        m = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
        if m:
            kw, rest = m.group(1), m.group(2)
            if kw in ("if", "ifdef", "ifndef"):
                if RESOLVED.search(rest):
                    c = evaluate(kw, rest, macros); st.append(["r", act, c, act and c]); act = act and c; out.append(""); continue
                st.append(["o", act]); out.append(l if act else ""); continue
            if kw in ("elif", "else"):
                if not st: raise Die("an #%s with no open conditional" % kw)
                f = st[-1]
                if f[0] == "r":
                    if kw == "else": f[3] = f[1] and not f[2]; f[2] = True
                    else:
                        if not RESOLVED.search(rest): raise Die("an #elif that names no resolved macro inside a resolved conditional")
                        c = evaluate("if", rest, macros); f[3] = f[1] and not f[2] and c; f[2] = f[2] or c
                    act = f[3]; out.append(""); continue
                out.append(l if f[1] else ""); continue
            if kw == "endif":
                if not st: raise Die("an #endif with no open conditional")
                f = st.pop(); act = f[1]; out.append("" if f[0] == "r" else (l if f[1] else "")); continue
        out.append(l if act else "")
    if st: raise Die("unbalanced conditionals")
    return "\n".join(out)

def strip(s):
    s = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    s = re.sub(r'"(\\.|[^"\\\n])*"', '""', s)
    return re.sub(r"^[ \t]*#[^\n]*", "", s, flags=re.M)        # every remaining directive line blanked (the union keeps both branches)

def funcs(code):
    out, depth, name, start = {}, 0, None, 0
    for m in re.finditer(r"[{}]", code):
        pos = m.start()
        if m.group() == "{":
            if depth == 0:
                head = code[max(code.rfind(";", 0, pos), code.rfind("}", 0, pos)) + 1:pos]
                mm = re.findall(r"([A-Za-z_]\w*)\s*\(", head)
                name = mm[-1] if mm and not re.match(r"\s*(typedef|struct|union|enum)\b[^()]*$", head) and "=" not in head else None
                if name in ("if", "for", "while", "switch"): name = None
                start = pos
            depth += 1
        else:
            depth -= 1
            if depth == 0 and name:
                out.setdefault(name, []).append(code[start:pos + 1]); name = None
    return out

def calls(body, fn):
    return [m.start() for m in re.finditer(r"\b%s\s*\(" % re.escape(fn), body)]

def under_not_active(body, pos):
    """is offset `pos` inside a block opened by `if (!g_fc_active) {`?"""
    stack = []
    for m in re.finditer(r"[{}]", body[:pos]):
        if m.group() == "{": stack.append(m.start())
        elif stack: stack.pop()
    for b in stack:
        head = body[max(body.rfind(";", 0, b), body.rfind("{", 0, b), body.rfind("}", 0, b)) + 1:b]
        if re.fullmatch(r"\s*if\s*\(\s*!\s*g_fc_active\s*\)\s*", head): return True
    return False

def load(root, vname):
    d = os.path.join(root, "src/hal/rpi4"); F = {}
    for f in sorted(os.listdir(d)):
        if f.endswith(".c"):
            raw = open(os.path.join(d, f), encoding="utf-8", errors="replace").read()
            F[f] = funcs(strip(view(raw, None if vname == "U" else VIEWS[vname])))
    return F

def rows(root):
    R = {}
    try:
        V = {v: load(root, v) for v in ("U", "F", "M", "CAL", "USB")}
    except Die as e:
        return {k: ["the view evaluator died: %s" % e] for k in ("M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9")}
    main_raw = open(os.path.join(root, "src/hal/rpi4/main.c"), encoding="utf-8", errors="replace").read()
    cml = open(os.path.join(root, "src/hal/rpi4/CMakeLists.txt"), encoding="utf-8", errors="replace").read()
    # M1 (in F: every flip accessor visible)
    fb = V["F"]["am_fb_rpi4.c"]
    allf = {n: b for n, bs in fb.items() for b in bs}
    reach, ch = {"mbox_call"}, True
    while ch:
        ch = False
        for n, b in allf.items():
            if n not in reach and any(calls(b, r) for r in reach): reach.add(n); ch = True
    pub = sorted(n for n in reach if n.startswith("am_fb_rpi4_"))
    R["M1"] = [] if pub == sorted(P2_API) else ["the public mailbox API is %s, want P2's nine and R0567's %s" % (pub, sorted(P2_API))]
    # M2 (the union)
    callers = set()
    for f, fs in V["U"].items():
        if f == "am_fb_rpi4.c": continue
        for n, bs in fs.items():
            if any(calls(b, a) for b in bs for a in P2_API): callers.add(n)
    R["M2"] = [] if sorted(callers) == sorted(P2_CALLERS) else ["the callers of the mailbox API outside am_fb_rpi4.c are %s, want P2's %s" % (sorted(callers), sorted(P2_CALLERS))]
    # M3
    bad = []
    for v in ("F", "M", "CAL", "USB"):   # [R0568, spec 10.3: and the USB-host view]
        for f, fs in V[v].items():
            if f == "am_fb_rpi4.c": continue
            for n, bs in fs.items():
                for b in bs:
                    used = [a for a in P2_API if calls(b, a)]
                    if not used or n in BOOT: continue
                    if n not in ("gov_present_gated", "ks_on_status"): bad.append("%s: run-phase caller %s:%s of %s" % (v, f, n, used)); continue
                    for a in ("am_fb_rpi4_flip", "am_fb_rpi4_query_health"):
                        for p in calls(b, a):
                            if not under_not_active(b, p): bad.append("%s: %s calls %s outside an if (!g_fc_active) block" % (v, n, a))
                    if calls(b, "am_fb_rpi4_set_vsync_once"): bad.append("%s: %s calls the vsync tag" % (v, n))
        mfs = V[v].get("main.c", {})
        for gone in ("vs_flip_now", "vs_poll", "vs_calibrate"):
            if gone in mfs: bad.append("%s: %s is defined in the view" % (v, gone))
        for n in ("gov_field_at", "ks_drain"):
            for b in mfs.get(n, []):
                if calls(b, "vs_poll"): bad.append("%s: %s calls vs_poll" % (v, n))
    def under(raw, rx_def, guard):
        m = re.search(rx_def, raw, re.M)
        if not m: return None
        depth = []
        for l in raw[:m.start()].split("\n"):
            mm = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
            if not mm: continue
            if mm.group(1) in ("if", "ifdef", "ifndef"): depth.append((mm.group(1), mm.group(2).split("/*")[0].strip(), False))
            elif mm.group(1) in ("else", "elif") and depth: k, e, _ = depth[-1]; depth[-1] = (k, e, True)
            elif mm.group(1) == "endif" and depth: depth.pop()
        return guard in [(k, e, el) for k, e, el in depth]
    for fn in ("vs_flip_now", "vs_poll"):
        if under(main_raw, r"^static void %s\(void\)\s*$" % fn, ("ifndef", "AM_CORES_FLIP", False)) is not True:
            bad.append("the source's definition of %s is not under #ifndef AM_CORES_FLIP" % fn)
    if under(main_raw, r"^static void vs_calibrate\(void\)\s*$", ("ifdef", "AMINDS_VSYNC_ALIGN", False)) is not True:
        bad.append("vs_calibrate is not inside #ifdef AMINDS_VSYNC_ALIGN")
    for site in (r"^\s*vs_poll\(\);\s+/\* R0510-B: the deferred flip, if its vsync is due \*/", r"^\s*vs_poll\(\);\s+/\* R0510-B: the deferred flip at the display's vblank"):
        if under(main_raw, site, ("ifndef", "AM_CORES_FLIP", False)) is not True: bad.append("a vs_poll call site is not under #ifndef AM_CORES_FLIP (%s)" % site[:40])
    if not re.search(r"add_compile_options\(\s*-Wall -Wextra -Werror\b", cml): bad.append("CMakeLists.txt's global options are not -Wall -Wextra -Werror")
    R["M3"] = bad
    # M4
    bad = []
    for v in ("F", "M"):
        bs = V[v]["main.c"].get("ks_on_start", [])
        if len(bs) != 1: bad.append("%s: ks_on_start defined %d time(s)" % (v, len(bs))); continue
        b = bs[0]; fs = calls(b, "fc_start")
        if len(fs) != 1: bad.append("%s: ks_on_start calls fc_start %d time(s)" % (v, len(fs))); continue
        mail = ["ks_storage_load"] + P2_API + P2_CALLERS
        late = [a for a in mail if a != "fc_start" and any(p > fs[0] for p in calls(b, a))]
        if not calls(b, "ks_storage_load") or late: bad.append("%s: in ks_on_start, after fc_start: %s%s" % (v, late, "" if calls(b, "ks_storage_load") else "; no ks_storage_load"))
    mk = re.search(r"#ifdef AMINDS_VSYNC_ALIGN\n(.*?)\n#else\n(.*?)\n#endif", main_raw[main_raw.find("static void ks_on_start(void *ctx)"):], re.S)
    if not mk or "vs_calibrate();" not in mk.group(1) or "fc_start();" not in mk.group(2): bad.append("fc_start is not in the #else branch of #ifdef AMINDS_VSYNC_ALIGN where vs_calibrate stood")
    R["M4"] = bad
    # M5
    bad = []
    for v in ("F", "M", "CAL"):
        b = (V[v]["am_fb_rpi4.c"].get("mbox_call") or [""])[0]
        first = re.match(r"\{\s*([^;{]*)", b)
        if not first or not re.match(r"if\s*\(\s*g_fb_mbox_closed\s*\)", first.group(1).strip()): bad.append("%s: mbox_call's first statement is not if (g_fb_mbox_closed)" % v)
    R["M5"] = bad
    # M6
    bad = []
    asg = "g_flip_ctx.shared = (uint64_t)(uintptr_t)&g_flip_shared;"
    for v in ("M", "CAL"):
        b = (V[v]["main.c"].get("kernel_main") or [""])[0]
        a = [m.start() for m in re.finditer(re.escape(asg), b)]; r = calls(b, "smp_rpi4_release_all")
        anyasg = len(re.findall(r"\bg_flip_ctx\s*\.\s*shared\s*=(?!=)", b))
        if len(a) != 1 or anyasg != 1 or len(r) != 1 or a[0] > r[0]: bad.append("%s: kernel_main assigns the descriptor %d time(s) (the address-of form %d) and releases %d time(s); the assignment must be one, address-of, before the release" % (v, anyasg, len(a), len(r)))
    R["M6"] = bad
    # M7
    bad = []
    for v in ("F", "M"):
        b = (V[v]["main.c"].get("fc_start") or [""])[0]
        i1, i2 = b.find("g_fc_active = 1;"), b.find("g_fb_mbox_closed = 1;")
        i3 = b.find("atomic_store_explicit(&c->start, 1u, memory_order_release);")
        if not (0 <= i1 < i2 < i3): bad.append("%s: in fc_start g_fc_active = 1 (%d), g_fb_mbox_closed = 1 (%d), the start store (%d) are not in that order" % (v, i1, i2, i3))
    R["M7"] = bad
    # M8 (C-B4: evaluated in F)
    bad = []; note = ""
    parta = "is refused in Gate 3 part A" in cml
    sites = [(f, n) for f, fs in V["F"].items() for n, bs in fs.items() for b in bs if calls(b, "am_fb_rpi4_set_cut_hook")]
    want = 0 if parta else 1
    if len(sites) != want: bad.append("F: am_fb_rpi4_set_cut_hook is called at %s, want %d site(s)%s" % (sites, want, " (Gate 3 part A: the cut is refused at configure, not built)" if parta else ""))
    if want == 1 and sites:
        b = V["F"]["main.c"].get("fc_start", [""])[0]
        if sites != [("main.c", "fc_start")] or not (0 <= b.find("g_fc_active = 1;") < b.find("am_fb_rpi4_set_cut_hook")): bad.append("F: the cut hook is not installed in fc_start after g_fc_active = 1")
    kc = V["F"]["main.c"].get("ks_cut", [])
    if parta and kc: bad.append("F: ks_cut exists while the cut is refused at configure")
    if not parta and (len(kc) != 1 or not re.match(r"\{\s*if\s*\(\s*!\s*g_fc_active\s*\)\s*return\s*;", kc[0])): bad.append("F: ks_cut does not begin if (!g_fc_active) return;")
    for v in ("M", "CAL"):
        s2 = [(f, n) for f, fs in V[v].items() for n, bs in fs.items() for b in bs if calls(b, "am_fb_rpi4_set_cut_hook")]
        if s2 or V[v]["main.c"].get("ks_cut"): bad.append("%s: a cut hook call site or ks_cut in a cut-off view" % v)
    if parta and not bad: note = "PENDING part B: the cut is refused at configure, so F holds no call site and no ks_cut (the expected count while the placeholder stands; exactly one after it)"
    R["M8"] = bad; R["M8note"] = note
    R["M9"] = m9(root)
    return R


def m9(root):
    """[R0567, ADR-0089 D6.7; spec 10.3] the probe's call chain, over src/hal/rpi4/*.c and *.h (the union: nothing resolved)"""
    bad = []
    d = os.path.join(root, "src/hal/rpi4")
    raw = {f: open(os.path.join(d, f), encoding="utf-8", errors="replace").read() for f in sorted(os.listdir(d)) if f.endswith((".c", ".h"))}
    st = {f: strip(t) for f, t in raw.items()}
    fn = {f: funcs(t) for f, t in st.items()}
    def guards(text, pos):
        """the stack of conditionals open at offset pos of the raw text"""
        stk = []
        for l in text[:pos].split("\n"):
            mm = re.match(r"^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)$", l)
            if not mm: continue
            if mm.group(1) in ("if", "ifdef", "ifndef"): stk.append((mm.group(1), mm.group(2).split("/*")[0].strip()))
            elif mm.group(1) == "endif" and stk: stk.pop()
            elif mm.group(1) in ("else", "elif") and stk: stk[-1] = (mm.group(1), stk[-1][1])
        return stk
    # (a)
    for f, rx in (("am_fb_rpi4.c", r"^int am_fb_rpi4_probe_property\("), ("am_fb_rpi4.h", r"^int am_fb_rpi4_probe_property\(")):
        m = re.search(rx, raw.get(f, ""), re.M)
        if not m: bad.append("(a) am_fb_rpi4_probe_property is not %s in %s" % ("defined" if f.endswith(".c") else "declared", f)); continue
        # [R0568, spec 10.3 (a): inside the widened directive, `#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)`]
        if ("if", "defined(AM_USB_PROBE) || defined(AM_CORES_USB)") not in guards(raw[f], m.start()): bad.append("(a) %s's am_fb_rpi4_probe_property is not inside #if defined(AM_USB_PROBE) || defined(AM_CORES_USB)" % f)
    # (b)
    callers = sorted({(f, n) for f, fs in fn.items() for n, bs in fs.items() for b in bs if calls(b, "am_fb_rpi4_probe_property") and n != "am_fb_rpi4_probe_property"})
    # [R0568, ADR-0090 Amends row 5, spec 10.3 (b): the callers are usb_probe.c's usbp_prop and usb_boot.c's usb0_prop (one per image, R0568-1)]
    if callers != [("usb_boot.c", "usb0_prop"), ("usb_probe.c", "usbp_prop")]: bad.append("(b) the callers of am_fb_rpi4_probe_property are %s, want usb_probe.c's usbp_prop and usb_boot.c's usb0_prop" % callers)
    # (c), (d)
    sites = [(f, n) for f, fs in fn.items() for n, bs in fs.items() for b in bs for _ in calls(b, "usb_probe_run")]
    if sites != [("main.c", "kernel_main")]: bad.append("(c) usb_probe_run is called at %s, want once, from kernel_main" % sites)
    km = raw.get("main.c", "")
    ks = km.find("void kernel_main(")
    cs = [m.start() for m in re.finditer(r"^\s*usb_probe_run\(\);", km, re.M)]
    if len(cs) != 1 or ks < 0 or cs[0] < ks: bad.append("(c) kernel_main does not hold one `usb_probe_run();` line")
    else:
        c = cs[0]
        rel, mk, ami = km.rfind("smp_rpi4_release_all();", ks, c), km.find('marker("5', c), km.find("am_machine_init(", c)
        if ("ifdef", "AM_USB_PROBE") not in guards(km, c): bad.append("(c) the call is not under #ifdef AM_USB_PROBE")
        if rel < 0 or km.find('marker("5', ks, c) >= 0: bad.append("(c) the call is not after smp_rpi4_release_all(); and before marker(\"5")
        if mk < 0: bad.append("(c) no marker(\"5 after the call")
        if ami < 0 or (mk >= 0 and ami < mk) or km.find("am_machine_init(", ks, c) >= 0: bad.append("(d) the call does not precede am_machine_init")
    # [R0568, spec 10.3 (c), (d): usb_boot_run likewise, under #ifdef AM_CORES_USB]
    sites = [(f, n) for f, fs in fn.items() for n, bs in fs.items() for b in bs for _ in calls(b, "usb_boot_run")]
    if sites != [("main.c", "kernel_main")]: bad.append("(c) usb_boot_run is called at %s, want once, from kernel_main" % sites)
    cs = [m.start() for m in re.finditer(r"^\s*usb_boot_run\(\);", km, re.M)]
    if len(cs) != 1 or ks < 0 or cs[0] < ks: bad.append("(c) kernel_main does not hold one `usb_boot_run();` line")
    else:
        c = cs[0]
        rel, mk, ami = km.rfind("smp_rpi4_release_all();", ks, c), km.find('marker("5', c), km.find("am_machine_init(", c)
        if ("ifdef", "AM_CORES_USB") not in guards(km, c): bad.append("(c) usb_boot_run's call is not under #ifdef AM_CORES_USB")
        if rel < 0 or km.find('marker("5', ks, c) >= 0: bad.append("(c) usb_boot_run's call is not after smp_rpi4_release_all(); and before marker(\"5")
        if mk < 0: bad.append("(c) no marker(\"5 after usb_boot_run's call")
        if ami < 0 or (mk >= 0 and ami < mk) or km.find("am_machine_init(", ks, c) >= 0: bad.append("(d) usb_boot_run's call does not precede am_machine_init")
    # (e)
    def nonstatic(src, allowed, fname):
        out = []; depth = 0; last = 0
        for m in re.finditer(r"[{};]", src):
            ch = m.group()
            if ch == "{":
                if depth == 0:
                    head = src[last:m.start()]
                    nm = re.findall(r"([A-Za-z_]\w*)\s*\(", head)
                    if nm and "=" not in head and not re.match(r"\s*(typedef|struct|union|enum)\b", head) and nm[-1] not in ("if", "for", "while", "switch"):
                        if nm[-1] not in allowed and not re.match(r"\s*static\b", head):
                            out.append("(e) %s's %s is not static" % (fname, nm[-1]))
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0: last = m.end()
            elif depth == 0:
                last = m.end()
        return out
    ub = st.get("usb_boot.c", "")
    if not ub: bad.append("(e) usb_boot.c is missing")
    # R0573 (2026-11-28, found by the verify's fifth attempt): usb0_kb_capture, usb0_kb_cap_rd and usb0_kb_cap_wr (KB-13.3, under AM_CORES_USB_KBD)
    # are called from main.c's ks_on_status; they read the cells only, and (f) below now proves they reach no mailbox function.
    bad += nonstatic(ub, ("usb_boot_run", "usb0_prop", "usb0_status_field", "usb0_after_status",
                          "usb0_kb_capture", "usb0_kb_cap_rd", "usb0_kb_cap_wr"), "usb_boot.c")   # usb0_after_status: G3-F5
    for f, t in st.items():
        k = len(re.findall(r"\busb0_prop\b", t))
        if f == "usb_boot.c": continue
        if f == "usb_boot.h":
            if k != 1: bad.append("(e) usb_boot.h names usb0_prop %d times, want its one declaration" % k)
        elif k: bad.append("(e) %s names usb0_prop" % f)
    # (f) [R0568, spec 10.3]: the status-line functions reach no mailbox function (the source call graph, every file of the set)
    allfn = {}
    for f, fs in fn.items():
        for n, bs in fs.items(): allfn.setdefault(n, []).extend(bs)
    MAILBOX = set(P2_API) | {"mbox_call", "usbp_prop", "usb0_prop"}
    for root_fn in ("usb0_status_field", "usb0_after_status", "usb0_kb_capture", "usb0_kb_cap_rd", "usb0_kb_cap_wr"):   # the kb_ three: R0573
        if root_fn not in allfn:
            if root_fn.startswith("usb0_kb_"): continue   # R0573's three exist only in a tree that has R0573
            bad.append("(f) %s is not defined" % root_fn); continue
        seen, todo = {root_fn}, [root_fn]
        while todo:
            n = todo.pop()
            for b in allfn.get(n, []):
                for c2 in set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", b)):
                    if c2 in allfn and c2 not in seen: seen.add(c2); todo.append(c2)
                    if c2 in MAILBOX: bad.append("(f) %s reaches %s (through %s)" % (root_fn, c2, n))
    # (e)
    up = st.get("usb_probe.c", "")
    depth = 0; last = 0
    for m in re.finditer(r"[{};]", up):
        ch = m.group()
        if ch == "{":
            if depth == 0:
                head = up[last:m.start()]
                nm = re.findall(r"([A-Za-z_]\w*)\s*\(", head)
                if nm and "=" not in head and not re.match(r"\s*(typedef|struct|union|enum)\b", head) and nm[-1] not in ("if", "for", "while", "switch"):
                    if nm[-1] not in ("usb_probe_run", "usbp_prop") and not re.match(r"\s*static\b", head):
                        bad.append("(e) usb_probe.c's %s is not static" % nm[-1])
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0: last = m.end()
        elif depth == 0:
            last = m.end()
    if not up: bad.append("(e) usb_probe.c is missing")
    for f, t in st.items():
        k = len(re.findall(r"\busbp_prop\b", t))
        if f == "usb_probe.c": continue
        if f == "usb_probe_hw.h":
            if k != 1: bad.append("(e) usb_probe_hw.h names usbp_prop %d times, want its one declaration" % k)
        elif k: bad.append("(e) %s names usbp_prop" % f)
    return bad

TITLE = {"M1": "am_fb_rpi4.c's public mailbox API is P2's nine", "M2": "its callers outside am_fb_rpi4.c are P2's list",
         "M3": "flip views: run-phase callers, the flip and the health query under if (!g_fc_active), no vsync tag, vs_poll/vs_flip_now out, -Werror",
         "M4": "fc_start in ks_on_start's #else, after ks_storage_load and every mailbox call", "M5": "mbox_call tests g_fb_mbox_closed first",
         "M6": "the descriptor assigned once, address-of, before the release", "M7": "g_fc_active, then g_fb_mbox_closed, then ctl.start",
         "M8": "the cut hook (C-B4, view F): one site in fc_start after g_fc_active, ks_cut guarded; none in M and CAL",
         "M9": "R0567's probe: am_fb_rpi4_probe_property under AM_USB_PROBE, called only by usbp_prop; usb_probe_run once, in kernel_main, before marker 5 and am_machine_init; the chain closed"}
TITLE["M1"] = "am_fb_rpi4.c's public mailbox API is P2's nine and R0567's probe call"
ORDER = ["M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9"]
R = rows(ROOT); bad = 0
print("=== R0546 check_flip_mbox.sh: the mailbox's one owner after the handover (ADR-0084 D3; SPEC 4.4) ===")
for k in ORDER:
    print("  [%s] %s %s%s" % ("FAIL" if R[k] else "PASS", k, TITLE[k], (": " + "; ".join(R[k][:3])) if R[k] else (" - " + R["M8note"] if k == "M8" and R.get("M8note") else "")))
    bad += bool(R[k])
if SELF:
    def edit(t, f, old, new):
        p = os.path.join(t, "src/hal/rpi4", f); s = open(p, encoding="utf-8").read()
        assert old in s, (f, old[:60]); open(p, "w", encoding="utf-8").write(s.replace(old, new, 1))
    MUT = [
        ("the cut hook installed where g_fb_sink is made", "M8", lambda t: edit(t, "main.c", "        g_fb_sink = am_fb_rpi4_sink(&g_fb);\n        g_audio_sink = am_audio_rpi4_sink(&g_audio);\n        guest_set_present_log",
            "        g_fb_sink = am_fb_rpi4_sink(&g_fb);\n#ifdef AM_CORES_FLIP_CUT\n        am_fb_rpi4_set_cut_hook(&g_fb, ks_cut, NULL);\n#endif\n        g_audio_sink = am_audio_rpi4_sink(&g_audio);\n        guest_set_present_log")),
        ("a new caller of the mailbox API", "M2", lambda t: edit(t, "main.c", "static void ks_kbrst_prime(void *ctx)\n{", "static void zz_new_caller(void) { uint32_t m; (void)am_fb_rpi4_query_dma_mask(&m); }\nstatic void ks_kbrst_prime(void *ctx)\n{")),
        ("M4's order swapped (fc_start before ks_storage_load)", "M4", lambda t: (edit(t, "main.c", "    fc_start();             /* R0546", "    /* moved */             /* R0546"),
                                                                                       edit(t, "main.c", "    ks_storage_load((am_machine_t *)ctx);\n", "#ifdef AM_CORES_FLIP\n    fc_start();\n#endif\n    ks_storage_load((am_machine_t *)ctx);\n"))),
        ("the guard removed", "M5", lambda t: edit(t, "am_fb_rpi4.c", "    if (g_fb_mbox_closed) {\n        if (!g_fb_mbox_warned) {", "    if (0) {\n        if (!g_fb_mbox_warned) {")),
        ("vs_poll left under the flip (gov_field_at's call site)", "M3", lambda t: (edit(t, "main.c", "#ifndef AM_CORES_FLIP   /* R0546 (ADR-0084 D8.6): R0510-B's dormant flip and poll", "#if 1   /* mutant: R0510-B's dormant flip and poll"),
                                                                                    edit(t, "main.c", "#ifndef AM_CORES_FLIP   /* R0546 (ADR-0084 D8.6) */\n        vs_poll();", "#if 1\n        vs_poll();"))),
        ("the descriptor filled after the release", "M6", lambda t: (edit(t, "main.c", "    g_flip_ctx.shared = (uint64_t)(uintptr_t)&g_flip_shared;\n", ""),
                                                                     edit(t, "main.c", "    smp_rpi4_release_all();     /* R0535", "    smp_rpi4_release_all();\n#ifdef AM_CORES_FLIP\n    g_flip_ctx.shared = (uint64_t)(uintptr_t)&g_flip_shared;\n#endif\n    /* R0535"))),
        ("the flip called without the g_fc_active test", "M3", lambda t: edit(t, "main.c", "        if (!g_fc_active) {   /* R0546 (ADR-0084 D8.7): the not-started path", "        if (1) {   /* mutant: the not-started path")),
        ("g_fb_mbox_closed set first", "M7", lambda t: (edit(t, "main.c", "    g_fc_active = 1;\n#ifdef AM_CORES_FLIP_CUT\n", "    g_fb_mbox_closed = 1;\n    g_fc_active = 1;\n#ifdef AM_CORES_FLIP_CUT\n"),
                                                        edit(t, "main.c", "#endif\n    g_fb_mbox_closed = 1;                 /* from here", "#endif\n    /* mutant: moved */                 /* from here"))),   # [part B: the hook now sits between the two]
        ("the hook's call removed from fc_start (part B: exactly one site is required)", "M8",
            lambda t: edit(t, "main.c", "    am_fb_rpi4_set_cut_hook(&g_fb, ks_cut, &g_fb);", "    /* mutant: no hook */")),
        ("ks_cut without its guard (part B)", "M8", lambda t: edit(t, "main.c", "    if (!g_fc_active) return;\n    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;", "    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;")),
        # [R0567, spec 12: K9a-K9d]
        ("K9a usb_probe_run called after marker 5", "M9", lambda t: (edit(t, "main.c", "#ifdef AM_USB_PROBE\n    usb_probe_run();    /* R0567", "#ifdef AM_USB_PROBE\n    /* moved */    /* R0567"),
            edit(t, "main.c", '    marker("5 C environment live, machine model linked");\n', '    marker("5 C environment live, machine model linked");\n#ifdef AM_USB_PROBE\n    usb_probe_run();\n#endif\n'))),
        ("K9b a new main.c function zz_probe_caller calls am_fb_rpi4_probe_property", "M2", lambda t: edit(t, "main.c", "static void ks_kbrst_prime(void *ctx)\n{",
            "static void zz_probe_caller(void) { uint32_t a, b, c; (void)am_fb_rpi4_probe_property(1u, 0u, 0u, &a, &b, &c); }\nstatic void ks_kbrst_prime(void *ctx)\n{")),
        # [R0568, spec 10.3: K9c's anchor re-cut to the widened directive; the mutant must still fail M9 (a)]
        ("K9c am_fb_rpi4_probe_property outside its #if (the widened directive)", "M9", lambda t: edit(t, "am_fb_rpi4.c", "#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 9): the probe or the USB host (usb0_prop) */\n/*\n * R0567 (ADR-0089 D6.3, D6.7; RATIFIED by Francesco 2026-11-23, \"a: ratifico (D1 a) (Recommended)\"; spec 5.2): THE PROBE'S PROPERTY CALL.",
            "#if 1\n/*\n * R0567 (ADR-0089 D6.3, D6.7; RATIFIED by Francesco 2026-11-23, \"a: ratifico (D1 a) (Recommended)\"; spec 5.2): THE PROBE'S PROPERTY CALL.")),
        ("K9d the run-phase ks_on_status calls usbp_prop", "M9", lambda t: edit(t, "main.c", "static void ks_on_status(void *ctx, uint64_t seconds)\n{",
            "static void ks_on_status(void *ctx, uint64_t seconds)\n{\n    { uint32_t a, b, c; (void)usbp_prop(1u, 0u, 0u, &a, &b, &c); }")),
        # [R0568, spec 10.3: K9f-K9h]
        ("K9f the run-phase ks_on_status calls usb0_prop", "M9", lambda t: edit(t, "main.c", "static void ks_on_status(void *ctx, uint64_t seconds)\n{",
            "static void ks_on_status(void *ctx, uint64_t seconds)\n{\n    { uint32_t a, b, c; (void)usb0_prop(1u, 0u, 0u, &a, &b, &c); }")),
        ("K9g usb0_status_field calls am_fb_rpi4_probe_property", "M9", lambda t: edit(t, "usb_boot.c", "void usb0_status_field(void)\n{",
            "void usb0_status_field(void)\n{\n    { uint32_t a, b, c; (void)am_fb_rpi4_probe_property(1u, 0u, 0u, &a, &b, &c); }")),
        ("K9h usb_boot_run called after marker 5", "M9", lambda t: (edit(t, "main.c", "#ifdef AM_CORES_USB\n    usb_boot_run();     /* R0568", "#ifdef AM_CORES_USB\n    /* moved */     /* R0568"),
            edit(t, "main.c", '    marker("5 C environment live, machine model linked");\n', '    marker("5 C environment live, machine model linked");\n#ifdef AM_CORES_USB\n    usb_boot_run();\n#endif\n'))),
    ]
    for name, row, mut in MUT:
        t = tempfile.mkdtemp(prefix="r0546_mbox.")
        try:
            shutil.copytree(os.path.join(ROOT, "src/hal/rpi4"), os.path.join(t, "src/hal/rpi4"))
            try: mut(t)
            except AssertionError as e: print("  [FAIL] selftest cannot plant '%s': %s" % (name, e)); bad += 1; continue
            RR = rows(t); failed = [k for k in ORDER if RR[k]]
            ok = row in failed
            print("  [%s] selftest: mutant '%s' fails %s%s" % ("PASS" if ok else "FAIL", name, row, ("" if failed == [row] else " (rows failing: %s)" % failed)))
            bad += not ok
        finally:
            shutil.rmtree(t, ignore_errors=True)
print("check_flip_mbox: %s" % ("every row as declared" if not bad else "FAILURES above"))
sys.exit(1 if bad else 0)
PY
