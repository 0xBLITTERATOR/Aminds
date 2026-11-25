#!/usr/bin/env bash
#
# mutate_usbp.sh - R0567 Gate 3: THE MUTANTS K1-K28 of spec 12, and K29-K38 of spec 12 revision 5 (ADR-0089 Amendment A1, RATIFIED by
# Francesco 2026-11-23; added 2026-11-23 at R0567's Gate 3 on the corrective; A1.11 option (a), so K35 and K38 exist). Model in force: Opus 5.5.
#
# One scratch clone of the commit under test (git clone --shared: it reads this repository's objects, writes nothing in it), outside every
# work tree. First every killer runs on the UNMUTATED clone and must pass (a kill on a tree that already fails means nothing). Then, for each
# mutant: the clone is reset (git reset --hard; git clean -fdq, inside the clone only), the mutation planted by an exact edit that must apply
# exactly once (exit 3 otherwise: a vacuous mutant), and the named killers run; the mutant is KILLED iff at least one named killer fails
# (the row each killer reads is named where a check has several). A mutant that passes every killer is a FAIL of this script.
# Killers: T-SEQ and T-ENC (compiled from the clone with the host cc), T-MMU, T-STRUCT rows (c), (e), (g), check_flip_mbox.sh rows M2 and M9,
# T-READ, T-REF, check_smp_release.sh R8, check_smp_barrier.sh B12, check_audio_lazy_structure.sh row (d).
# Usage: bash mutate_usbp.sh [<commit>] [<mutant id>...]        (default: HEAD of this repository, every mutant)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="$(git -C "${REPO}" rev-parse --verify "${1:-HEAD}^{commit}")" || exit 2
[ $# -gt 0 ] && shift
export TMPDIR="${TMPDIR:-/tmp}"
X="$(mktemp -d "${TMPDIR}/r0567_mut.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone -q --shared --no-checkout "${REPO}" "${X}/s" && git -C "${X}/s" checkout -q --detach "${C}" || { echo "[FAIL] cannot clone ${C}"; exit 2; }
echo "=== R0567 mutate_usbp.sh: K1-K38 on ${C:0:12} (a shared clone in ${X}/s) ==="
python3 -I -B - "${X}/s" "${X}" "$@" <<'PY'
import os, re, subprocess, sys
S, X, ONLY = sys.argv[1], sys.argv[2], sys.argv[3:]
H = os.path.join(S, "releases/R0567_USB_Board_Probe/tests/host")
G = os.path.join(H, "golden")
def sh(cmd, timeout=600):
    try:
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True, timeout=timeout, cwd=S)
        return r.returncode, r.stdout + r.stderr
    except subprocess.TimeoutExpired:
        return 124, "timeout"
CF = "cc -std=c17 -O2 -Wall -Wextra -Werror -DUSBP_HOST_FAKE -I %s/src/hal/rpi4 -I %s" % (S, H)
def tseq():
    rc, o = sh("%s -o %s/tseq %s/test_usbp_seq.c %s/src/hal/rpi4/usb_probe.c %s/src/hal/rpi4/pcie_rpi4.c %s/fake_xhc.c" % (CF, X, H, S, S, H))
    if rc: return False, "T-SEQ does not build"
    rc, o = sh("timeout 60 %s/tseq %s" % (X, G), timeout=90)
    if rc == 124: return False, "T-SEQ ran past its 60 s bound"
    fl = [l.strip() for l in o.split("\n") if "[FAIL]" in l]
    return rc == 0, (fl[0][:150] if fl else "T-SEQ exit %d" % rc)
def tenc():
    rc, o = sh("%s -o %s/tenc %s/test_usbp_encode.c %s/src/hal/rpi4/pcie_rpi4.c %s/fake_xhc.c" % (CF, X, H, S, H))
    if rc: return False, "T-ENC does not build"
    rc, o = sh("%s/tenc" % X)
    fl = [l.strip() for l in o.split("\n") if "[FAIL]" in l]
    return rc == 0, (fl[0][:150] if fl else "T-ENC exit %d" % rc)
def tmmu():
    rc, o = sh("bash %s/run_usbp_mmu.sh %s" % (H, S))
    fl = [l.strip() for l in o.split("\n") if "[FAIL]" in l or "error" in l]
    return rc == 0, (fl[0][:150] if fl else "T-MMU exit %d" % rc)
def rowcheck(cmd, row, name):
    def f():
        rc, o = sh(cmd)
        m = [l.strip() for l in o.split("\n") if re.search(r"\[(PASS|FAIL)\] %s(?![A-Za-z0-9_])" % re.escape(row), l)]   # [Gate 3 fix: \b after "(c)" never matched]
        if not m: return False, "%s row %s not printed (exit %d)" % (name, row, rc)
        return m[0].startswith("[PASS]"), m[0][:150]
    return f
tstruct = lambda row: rowcheck("bash %s/check_usbp_structure.sh --root %s" % (H, S), "(%s)" % row, "T-STRUCT")
mbox = lambda row: rowcheck("bash %s/tests/check_flip_mbox.sh" % S, row, "check_flip_mbox")
r8 = rowcheck("bash %s/tests/check_smp_release.sh" % S, "R8", "check_smp_release")
b12 = rowcheck("bash %s/tests/check_smp_barrier.sh" % S, "B12", "check_smp_barrier")
alazy = rowcheck("bash %s/tests/check_audio_lazy_structure.sh" % S, "(d)", "check_audio_lazy_structure")
def tread():
    rc, o = sh("python3 -I -B %s/../target/read_s1.py --selftest %s" % (H, G))
    fl = [l.strip() for l in o.split("\n") if "[FAIL]" in l]
    return rc == 0, (fl[0][:150] if fl else "T-READ exit %d" % rc)
def tref():
    rc, o = sh("bash %s/check_usbp_refusals.sh %s" % (H, S))
    fl = [l.strip() for l in o.split("\n") if "[FAIL]" in l]
    return rc == 0, (fl[0][:150] if fl else "T-REF exit %d" % rc)
K = {"T-SEQ": tseq, "T-ENC": tenc, "T-MMU": tmmu, "T-STRUCT (c)": tstruct("c"), "T-STRUCT (e)": tstruct("e"), "T-STRUCT (g)": tstruct("g"),
     "M2": mbox("M2"), "M9": mbox("M9"), "T-READ": tread, "T-REF": tref, "R8": r8, "B12": b12, "audio_lazy (d)": alazy}
def edit(rel, old, new, count=1):
    p = os.path.join(S, rel); s = open(p, encoding="utf-8").read()
    n = s.count(old)
    if n != count: raise ValueError("%s: the edit applies %d time(s), want %d: %r" % (rel, n, count, old[:70]))
    open(p, "w", encoding="utf-8").write(s.replace(old, new))
UP, PC, MM, MAIN, FB, CM = "src/hal/rpi4/usb_probe.c", "src/hal/rpi4/pcie_rpi4.c", "src/hal/rpi4/mmu.c", "src/hal/rpi4/main.c", "src/hal/rpi4/am_fb_rpi4.c", "src/hal/rpi4/CMakeLists.txt"
RD = "releases/R0567_USB_Board_Probe/tests/target/read_s1.py"
def k20():
    import hashlib
    rel = "releases/R0567_USB_Board_Probe/tests/host/declared/src__hal__rpi4__mmu.c.patch"
    p = os.path.join(S, rel); L = open(p, encoding="utf-8").read().split("\n")
    i = next(n for n, l in enumerate(L) if l.startswith("+_Static_assert(USBP_L2_RC_INDEX"))
    del L[i]
    open(p, "w", encoding="utf-8").write("\n".join(L))
    old = hashlib.sha256(open(os.path.join(REPOPATCH), "rb").read()).hexdigest()
    new = hashlib.sha256(open(p, "rb").read()).hexdigest()
    edit("tests/r0542_frozen_view.py", '"src/hal/rpi4/mmu.c": "%s"' % old, '"src/hal/rpi4/mmu.c": "%s"' % new)   # re-pinned: only the patch is short
REPOPATCH = os.path.join(X, "mmu_patch_orig")
subprocess.run(["cp", os.path.join(S, "releases/R0567_USB_Board_Probe/tests/host/declared/src__hal__rpi4__mmu.c.patch"), REPOPATCH], check=True)
M = [   # (id, what, mutation, killers)
 ("K1", "usbp_hw_clean of the No Op TRB removed", lambda: edit(UP, "    usbp_hw_clean(trb, 16u);                         /* CPU -> controller", "    /* K1 */                         /* CPU -> controller"), ["T-SEQ"]),
 ("K2", "usbp_hw_civac before the event reads removed", lambda: edit(UP, "        usbp_hw_civac(t, 16u);\n", "", 2), ["T-SEQ"]),
 ("K3", "the S11 civac of the structures removed", lambda: edit(UP, "    usbp_hw_civac(usbp_dma, (uint32_t)sizeof usbp_dma);", "    /* K3 */"), ["T-SEQ"]),
 ("K4", "form B sent first (the two request words swapped)", lambda: (edit(UP, "#define USBP_REQ_A          0u ", "#define USBP_REQ_A          4u "),
     edit(UP, "#define USBP_REQ_B          4u ", "#define USBP_REQ_B          0u ")), ["T-SEQ", "T-ENC"]),
 ("K5", "form B never sent", lambda: edit(UP, "    if (!recA || !evA) {", "    if (0) {"), ["T-SEQ"]),
 ("K5b", "the evidence rule removed (XB read after form A whatever w50 says)", lambda: edit(UP, "        *evidence = usbp_evidence(w50_0, id, w50);", "        *evidence = usbp_evidence(w50_0, id, w50) || 1;"), ["T-SEQ"]),
 ("K6", "the CNR poll removed (S8)", lambda: edit(UP, "        pr = x_poll(usbp_st.caplen + USBP_OP_USBSTS, USBP_STS_CNR, 0u, USBP_MS, USBP_CNR_MAX_US, &sts, usbp_hw_now(), &t_cnr);",
     "        pr = 1; (void)sts;"), ["T-SEQ"]),
 ("K7", "ERDP written after every poll pass", lambda: edit(UP, "    if (took != 0u) {   /* never two equal ERDP writes", "    if (1) {   /* never two equal ERDP writes"), ["T-SEQ"]),
 ("K8", "CCS not toggled at the wrap", lambda: edit(UP, "            usbp_st.ccs ^= 1u;\n", ""), ["T-SEQ"]),
 ("K9a", "usb_probe_run called after marker 5", lambda: (edit(MAIN, "#ifdef AM_USB_PROBE\n    usb_probe_run();    /* R0567", "#ifdef AM_USB_PROBE\n    /* moved */    /* R0567"),
     edit(MAIN, '    marker("5 C environment live, machine model linked");\n', '    marker("5 C environment live, machine model linked");\n#ifdef AM_USB_PROBE\n    usb_probe_run();\n#endif\n')), ["M9"]),
 ("K9b", "a second caller of am_fb_rpi4_probe_property: a new main.c function zz_probe_caller", lambda: edit(MAIN, "static void ks_kbrst_prime(void *ctx)\n{",
     "static void zz_probe_caller(void) { uint32_t a, b, c; (void)am_fb_rpi4_probe_property(1u, 0u, 0u, &a, &b, &c); }\nstatic void ks_kbrst_prime(void *ctx)\n{"), ["M2", "M9"]),
 # [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23; spec revision 5, 10.3, 2026-11-24: K9c's anchor re-cut to R0568's widened
 #  directive (the mutant still fails M9 (a)); the text above is not otherwise changed]
 ("K9c", "am_fb_rpi4_probe_property outside its #if (the widened directive)", lambda: edit(FB, "#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 9): the probe or the USB host (usb0_prop) */\n/*\n * R0567 (ADR-0089 D6.3, D6.7; RATIFIED by Francesco 2026-11-23, \"a: ratifico (D1 a) (Recommended)\"; spec 5.2): THE PROBE'S PROPERTY CALL.",
     "#if 1\n/*\n * R0567 (ADR-0089 D6.3, D6.7; RATIFIED by Francesco 2026-11-23, \"a: ratifico (D1 a) (Recommended)\"; spec 5.2): THE PROBE'S PROPERTY CALL."), ["M9"]),
 ("K9d", "a run-phase function (ks_on_status) calls usbp_prop", lambda: edit(MAIN, "static void ks_on_status(void *ctx, uint64_t seconds)\n{",
     "static void ks_on_status(void *ctx, uint64_t seconds)\n{\n    { uint32_t a, b, c; (void)usbp_prop(1u, 0u, 0u, &a, &b, &c); }"), ["M9"]),
 ("K9e", "usb_probe_run calls am_fb_rpi4_query_firmware_revision", lambda: edit(UP, "    usbp_s0_to_s5();\n    if (usbp_st.done) {",
     "#ifndef USBP_HOST_FAKE\n    { uint32_t fwr; (void)am_fb_rpi4_query_firmware_revision(&fwr); }\n#endif\n    usbp_s0_to_s5();\n    if (usbp_st.done) {"), ["M2", "T-STRUCT (g)"]),
 ("K10", "device_block -> normal_block for entry 490", lambda: edit(MM, "    g_level2_top[USBP_L2_RC_INDEX] = device_block(USBP_RC_BLOCK_PA);", "    g_level2_top[USBP_L2_RC_INDEX] = normal_block(USBP_RC_BLOCK_PA);"), ["T-MMU"]),
 ("K11", "entry 24 written as 64", lambda: edit(MM, "#define USBP_L1_WIN_INDEX (USBP_WIN_BLOCK_PA / GB)", "#define USBP_L1_WIN_INDEX (64ull)"), ["T-MMU"]),
 ("K12", "the link poll's bound removed (unbounded)", lambda: edit(PC, "        if (o->up || pcie_rpi4_us_since(first) >= PCIE_RPI4_LINK_MORE_US) {", "        if (o->up) { (void)first;"), ["T-SEQ"]),
 ("K13", "the bus-1 link check removed (configuration reads)", lambda: edit(PC, "int pcie_rpi4_cfg1_rd(uint32_t off, uint32_t *v)\n{\n    if (!pcie_rpi4_link_up()) {", "int pcie_rpi4_cfg1_rd(uint32_t off, uint32_t *v)\n{\n    if (0) {"), ["T-SEQ"]),
 ("K14", "BAR size not refused above 64 MB", lambda: edit(UP, "    if ((uint64_t)size > USBP_BAR_MAX) {", "    if (0) {"), ["T-SEQ"]),
 ("K15", "USBCMD written with INTE set at Run", lambda: edit(UP, "USBP_CMD_RS | USBP_CMD_INTE | USBP_CMD_HSEE, USBP_CMD_RS, &w, &r)", "USBP_CMD_RS | USBP_CMD_INTE | USBP_CMD_HSEE, USBP_CMD_RS | USBP_CMD_INTE, &w, &r)"), ["T-STRUCT (c)", "T-SEQ"]),
 ("K16", "a memset in usbp's zeroing", lambda: (edit(UP, "#include <stdint.h>\n", "#include <stdint.h>\nvoid *memset(void *, int, unsigned long);\n"),
     edit(UP, "    for (i = 0u; i < USBP_PAGES * USBP_PW; i++) {\n        usbp_dma[i] = 0u;   /* volatile 32-bit stores: never a memset (spec 1) */\n    }",
          "    (void)i; memset((void *)usbp_dma, 0, sizeof usbp_dma);")), ["T-STRUCT (e)", "audio_lazy (d)"]),
 ("K17", "the reader judging a RESULT FAIL capture as S1 PASS", lambda: (edit(RD, '    elif res and not res.startswith("RESULT PASS"):', '    elif False:'),
     edit(RD, '        row("L24", "PASS" if res.startswith("RESULT PASS") else "FAIL", res)', '        row("L24", "PASS", res)')), ["T-READ"]),
 ("K18", "the reader ignoring a WARNING flip-mbox", lambda: edit(RD, '    warn = [l for l in lines if "WARNING flip-mbox" in l]', '    warn = []'), ["T-READ"]),
 ("K19", "the probe option's refusal R0567-3 removed", lambda: edit(CM, '''if(AMINDS_USB_PROBE AND AMINDS_BOARD_HASH)                                           # R0567-3
    message(FATAL_ERROR "R0567: AMINDS_USB_PROBE=ON with AMINDS_BOARD_HASH=ON is refused - the hash image must not be perturbed (ADR-0089 D2.2). Type -DAMINDS_BOARD_HASH=OFF.")
endif()
''', ""), ["T-REF"]),
 ("K20", "R0567's declared mmu.c patch one line short (re-pinned)", k20, ["R8", "B12"]),
 ("K21", "the No Op TRB cleaned AFTER the doorbell write", lambda: (edit(UP, "    usbp_hw_clean(trb, 16u);                         /* CPU -> controller, BEFORE the doorbell (D4.3) */\n", ""),
     edit(UP, "        return -1;\n    }\n    t0 = usbp_hw_now();\n    first = t0;\n", "        return -1;\n    }\n    usbp_hw_clean(trb, 16u);\n    t0 = usbp_hw_now();\n    first = t0;\n")), ["T-SEQ"]),
 ("K22", "DISABLE skipped on FAIL", lambda: edit(UP, "    if (usbp_st.notified) {\n        usbp_disable();", "    if (0) {\n        usbp_disable();"), ["T-SEQ"]),   # [revision 5: the condition is notified (A1.11 (a.1)); it read cmd_written]
 ("K23", "the S11 readback skipped", lambda: edit(UP, "    if ((rbr[0] | rbr[1] | rbr[2] | rbr[3]) != 0u) {", "    if (0) {"), ["T-SEQ"]),
 ("K24", "the post-notify RC re-read removed", lambda: edit(UP, "    /* RC POST (Gate 2 C-2 (a))", "    return 1;\n    /* RC POST (Gate 2 C-2 (a))"), ["T-SEQ"]),
 ("K25", "the inbound window back to 1 GiB (RC_BAR2_LO 0x0F, SCB0 15)", lambda: edit("src/hal/rpi4/pcie_rpi4.h", "#define PCIE_RPI4_IN_SIZE   0x100000000ull", "#define PCIE_RPI4_IN_SIZE   0x40000000ull"), ["T-ENC"]),
 ("K26", "DISABLE's MMIO half without its guard (USBCMD written with CNR stuck or HCRST set)", lambda: (edit(UP, '    } else if ((sts & USBP_STS_CNR) != 0u) {\n        why = "cnr";', '    } else if (0) {\n        why = "cnr";'),
     edit(UP, '    } else if ((cmd & USBP_CMD_HCRST) != 0u) {\n        why = "hcrst";', '    } else if (0) {\n        why = "hcrst";')), ["T-SEQ"]),
 ("K27", "S8's validity test after the CNR poll instead of before it", lambda: edit(UP, "    if (usbp_st.caplen_valid) {\n        pr = x_poll(", "    if (1) {\n        pr = x_poll("), ["T-SEQ"]),
 # revision 5 (ADR-0089 Amendment A1, A1.9; spec 12's K29-K38)
 ("K29", "S0 as revision 4 (the seven other root-complex reads before S1)", lambda: edit(UP, "    v = pcie_rpi4_rd(PCIE_RPI4_SW_INIT_1);\n",
     "    v = pcie_rpi4_rd(PCIE_RPI4_SW_INIT_1);\n    (void)pcie_rpi4_rd(PCIE_RPI4_REVISION); (void)pcie_rpi4_rd(PCIE_RPI4_STATUS); (void)pcie_rpi4_rd(PCIE_RPI4_HARD_DEBUG);\n"
     "    (void)pcie_rpi4_rd(PCIE_RPI4_MISC_CTRL); (void)pcie_rpi4_rd(PCIE_RPI4_CFG_ID); (void)pcie_rpi4_rd(PCIE_RPI4_CFG_CLASS); (void)pcie_rpi4_rd(PCIE_RPI4_CFG_HDR);\n"), ["T-SEQ"]),
 ("K30", "S1r placed before S1's release write", lambda: edit(UP, "    pcie_rpi4_reset(&rs);\n    ln_begin(\"rc reset\");",
     "    for (i = 0u; i < USBP_S1R_N; i++) {\n        s1r[i] = pcie_rpi4_rd(usbp_s1r_off[i]);\n    }\n    pcie_rpi4_reset(&rs);\n    ln_begin(\"rc reset\");"), ["T-SEQ"]),
 ("K31", "S1's release-readback guard removed", lambda: edit(PC, "    o->released = (o->swinit & PCIE_RPI4_SW_INIT_BRIDGE) == 0u;", "    o->released = 1;"), ["T-SEQ"]),
 ("K32", "S5's Command-half mask removed", lambda: edit(UP, "    bdw[2] &= PCIE_RPI4_CMD_HALF;\n    bdr[2] &= PCIE_RPI4_CMD_HALF;\n", ""), ["T-SEQ"]),
 ("K33", "the S1 rd id marker removed", lambda: edit(UP, "        usbp_marker(1u, usbp_s1r_marker[i]);", "        if (i != 4u) {\n            usbp_marker(1u, usbp_s1r_marker[i]);\n        }"), ["T-SEQ", "T-READ"]),
 ("K34", "the reader's H15 rule restored to CCS 1 and speed 3", lambda: edit(RD, "        okp = f == dict(ccs=1, ped=0, pr=0, pls=7, pp=1)", "        okp = p1 & 1 == 1 and (p1 >> 10) & 0xF == 3"), ["T-READ"]),
 ("K35", "DISABLE skipped on a FAIL after the notify and before S8 (revision 4's condition)", lambda: edit(UP, "    if (usbp_st.notified) {\n        usbp_disable();",
     "    if (usbp_st.cmd_written) {\n        usbp_disable();"), ["T-SEQ"]),
 ("K36", "S3's release written rmw(SW_INIT_1, 0x3, 0x2) (bit 1 set again)", lambda: edit(PC, "    pcie_rpi4_rmw(PCIE_RPI4_SW_INIT_1, PCIE_RPI4_SW_INIT_PERST, 0u, &w, &r);",
     "    pcie_rpi4_rmw(PCIE_RPI4_SW_INIT_1, PCIE_RPI4_SW_INIT_BRIDGE | PCIE_RPI4_SW_INIT_PERST, PCIE_RPI4_SW_INIT_BRIDGE, &w, &r);"), ["T-SEQ"]),
 ("K37", "only the STATUS read moved before S1's release", lambda: edit(UP, "    v = pcie_rpi4_rd(PCIE_RPI4_SW_INIT_1);\n",
     "    v = pcie_rpi4_rd(PCIE_RPI4_SW_INIT_1);\n    (void)pcie_rpi4_rd(PCIE_RPI4_STATUS);\n"), ["T-SEQ"]),
 ("K38", "S8's pre-sizing Command write skipped", lambda: edit(UP, "    if (!cfg_wr(PCIE_RPI4_CFG_CMD, 0u) || !cfg_rd(PCIE_RPI4_CFG_CMD, &cmd0_r)) {",
     "    if (!cfg_rd(PCIE_RPI4_CFG_CMD, &cmd0_r)) {"), ["T-SEQ"]),
 ("K28", "an all-ones USBSTS counted as HCH = 1 in DISABLE", lambda: edit(UP, "            if (sts != USBP_ALL_ONES && (sts & USBP_STS_HCH) != 0u) {\n                hch = \"1\";", "            if ((sts & USBP_STS_HCH) != 0u) {\n                hch = \"1\";"), ["T-SEQ"]),
]
def reset():
    subprocess.run(["git", "-C", S, "reset", "-q", "--hard"], check=True)
    subprocess.run(["git", "-C", S, "clean", "-fdq"], check=True)
bad = 0
used = sorted({k for _, _, _, ks in M for k in ks})
print("--- the killers on the unmutated clone (each must pass)")
for k in used:
    ok, why = K[k]()
    print("  [%s] baseline %s: %s" % ("PASS" if ok else "FAIL", k, why if not ok else "passes"))
    bad += not ok
if bad:
    print("mutate_usbp: a killer fails on the unmutated tree; no mutant can be judged"); sys.exit(1)
nk = 0
for mid, what, mut, ks in M:
    if ONLY and mid not in ONLY: continue
    reset()
    try: mut()
    except (ValueError, StopIteration) as e:
        print("  [FAIL] %s %s: cannot plant (%s)" % (mid, what, e)); bad += 1; sys.exit(3)
    res = [(k,) + K[k]() for k in ks]
    killers = [(k, why) for k, ok, why in res if not ok]
    if killers:
        nk += 1
        print("  [PASS] %s KILLED (%s): %s" % (mid, what, "; ".join("%s: %s" % kw for kw in killers)))
    else:
        print("  [FAIL] %s SURVIVED (%s): %s" % (mid, what, "; ".join(k for k in ks)))
        bad += 1
reset()
n = len([m for m in M if not ONLY or m[0] in ONLY])
print("mutate_usbp: %d of %d mutant(s) killed%s" % (nk, n, "" if not bad else ", %d FAILURE(S)" % bad))
sys.exit(1 if bad else 0)
PY
rc=$?   # [Gate 3 fix: the script once ended with `exec python3`, which replaced the shell and skipped the EXIT trap: the clone stayed in TMPDIR]
exit "${rc}"
