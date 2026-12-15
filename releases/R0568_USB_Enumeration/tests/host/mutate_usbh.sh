#!/usr/bin/env bash
#
# mutate_usbh.sh - R0568 Gate 3: THE MUTANTS K1-K76 of spec revision 5, section 12 (with K45b, K46b-K46d and the twins K42, K54), and
# K77-K100 of revision 6 (ADR-0090 A2, RATIFIED 2026-11-25; spec section 12 as the delta's B8 reads it; K101 not applied, his Q2 a). Model in
# force: Opus 5.5. MUT_PLANT_ONLY=1 plants each mutant and resets, running no killer (a check that every edit still applies exactly). R0567's mutate_usbp.sh's form (releases/R0567_USB_Board_Probe/tests/host/mutate_usbp.sh): one scratch clone of the commit
# under test (git clone --shared; it writes nothing in this repository), outside every work tree. First every killer runs on the UNMUTATED
# clone and must pass (a kill on a tree that already fails means nothing). Then, for each mutant: the clone is reset (git reset --hard; git
# clean -fdq, inside the clone only), the mutation planted by exact edits that must apply exactly as counted (exit 3 otherwise: a vacuous
# mutant), and the named killers run; KILLED iff at least one named killer fails. A mutant that passes every killer is a FAIL of this script.
# Killers: T-ENUM (all scenarios, or the named ones), T-ENC-U, T-INTV, T-CELLS, T-BOOT, T-READ2, T-REF2, T-STRUCT-U (a), U-SRC (the U1-U12
# scan on the committed fixture with the clone's own sources: U1 and U4's source clauses), U-ELF (the scan on a USB-host image built in the
# clone, incrementally after the first build: K45, K45b, K46*), R8 (check_smp_release.sh), B12 (check_smp_barrier.sh).
# Equivalent mutants are argued in releases/R0568_USB_Enumeration/docs/gate3_record.md, not silently passed.
# Usage: bash mutate_usbh.sh [<commit>] [<mutant id>...]        (default: HEAD of this repository, every mutant)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="$(git -C "${REPO}" rev-parse --verify "${1:-HEAD}^{commit}")" || exit 2
[ $# -gt 0 ] && shift
export TMPDIR="${TMPDIR:-/tmp}"
X="$(mktemp -d "${TMPDIR}/r0568_mut.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
git clone -q --shared --no-checkout "${REPO}" "${X}/s" && git -C "${X}/s" checkout -q --detach "${C}" || { echo "[FAIL] cannot clone ${C}"; exit 2; }
echo "=== R0568 mutate_usbh.sh: K1-K100 on ${C:0:12} (a shared clone in ${X}/s) ==="
python3 -I -B - "${X}/s" "${X}" "$@" <<'PY'
import os, re, subprocess, sys, hashlib
S, X, ONLY = sys.argv[1], sys.argv[2], sys.argv[3:]
H = os.path.join(S, "releases/R0568_USB_Enumeration/tests/host")
H7 = os.path.join(S, "releases/R0567_USB_Board_Probe/tests/host")
TC = os.environ.get("RPI4_TOOLCHAIN_BIN", os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin"))
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image: the scratch configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable is deleted.]
def sh(cmd, timeout=900):
    try:
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True, timeout=timeout, cwd=S)
        return r.returncode, r.stdout + r.stderr
    except subprocess.TimeoutExpired:
        return 124, "timeout"
UNITS = " ".join("%s/src/hal/rpi4/%s.c" % (S, u) for u in ("usb_worker", "usb_xhci", "usb_enum", "usb_hub"))
FAKE = " ".join("%s/%s.c" % (H, f) for f in ("fake_xhc_u", "fake_hub_u", "fake_dev_u"))
CF = "cc -std=c11 -O2 -Wall -Wextra -Werror -DUSBH_HOST_FAKE -I %s/src/hal/rpi4 -I %s" % (S, H)
def fails_of(o): return [l.strip() for l in o.split("\n") if "[FAIL]" in l]
def tenum(*scen):
    def f():
        rc, o = sh("%s -o %s/tenum %s/test_usbh_enum.c %s %s" % (CF, X, H, FAKE, UNITS))
        if rc: return False, "T-ENUM does not build: %s" % o.strip().split("\n")[0][:120]
        outs = []
        for s_ in (scen or ("",)):
            rc, o = sh("timeout 300 %s/tenum %s/golden %s" % (X, H, s_), timeout=330)
            if rc: fl = fails_of(o); return False, (fl[0][:150] if fl else "T-ENUM %s exit %d" % (s_, rc))
        return True, "T-ENUM passes"
    return f
def tenc():
    rc, o = sh("%s -o %s/tenc %s/test_usbh_encode.c %s %s" % (CF, X, H, FAKE, UNITS))
    if rc: return False, "T-ENC-U does not build"
    rc, o = sh("%s/tenc" % X); fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "T-ENC-U exit %d" % rc)
def tintv():
    rc, o = sh("%s -o %s/tintv %s/test_usbh_interval.c %s %s" % (CF, X, H, FAKE, UNITS))
    if rc: return False, "T-INTV does not build"
    rc, o = sh("%s/tintv" % X); fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "T-INTV exit %d" % rc)
def tcells():
    rc, o = sh("cc -std=gnu11 -O1 -Wall -Wextra -Werror -DUSBH_HOST_FAKE -DUSBP_HOST_FAKE -I %s/src/hal/rpi4 -I %s/include -I %s -o %s/tcells %s/test_usbh_cells.c %s/src/hal/rpi4/pcie_rpi4.c %s"
               % (S, S, H, X, H, S, UNITS))
    if rc: return False, "T-CELLS does not build: %s" % o.strip().split("\n")[0][:120]
    rc, o = sh("%s/tcells" % X); fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "T-CELLS exit %d" % rc)
def tboot():
    rc, o = sh("cc -std=gnu11 -O1 -Wall -Wextra -Werror -Wno-unused-function -DUSBH_HOST_FAKE -DUSBP_HOST_FAKE -I %s/src/hal/rpi4 -I %s/include -I %s -I %s -o %s/tboot %s/test_usb0_boot.c %s/src/hal/rpi4/pcie_rpi4.c"
               % (S, S, H, H7, X, H, S))
    if rc: return False, "T-BOOT does not build: %s" % o.strip().split("\n")[0][:120]
    rc, o = sh("timeout 120 %s/tboot %s/golden_boot" % (X, H), timeout=150); fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "T-BOOT exit %d" % rc)
def tread():
    rc, o = sh("python3 -I -B %s/../target/read_s2.py --selftest" % H); fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "T-READ2 exit %d" % rc)
def tref():
    rc, o = sh("bash %s/check_usbh_refusals.sh %s" % (H, S)); fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "T-REF2 exit %d" % rc)
def rowcheck(cmd, row, name):
    def f():
        rc, o = sh(cmd)
        m = [l.strip() for l in o.split("\n") if re.search(r"\[(PASS|FAIL)\] %s(?![A-Za-z0-9_])" % re.escape(row), l)]
        if not m: return False, "%s row %s not printed (exit %d)" % (name, row, rc)
        return m[0].startswith("[PASS]"), m[0][:150]
    return f
FX = os.path.join(H, "fixture_usb_worker")
def usrc():
    rc, o = sh("python3 -I -B %s/tests/usb_worker_scan.py %s/dis.txt %s/nm.txt %s/objs %s %s/base_smp_entry.S" % (S, FX, FX, FX, S, FX))
    fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "U-SRC exit %d" % rc)
BU = os.path.join(X, "bU")
def uelf():
    env = "PATH=%s:$PATH" % TC
    if not os.path.isdir(BU):
        rc, o = sh("%s cmake -B %s -S %s/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=%s/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0568-mut "
                   "-DAMINDS_KICKSTART_ROM=ON -DAMINDS_DISK_IMAGE=Wb13_1.adf -DAMINDS_USB_HOST=ON" % (env, BU, S, S))
        if rc: return False, "U does not configure"
    rc, o = sh("%s nice -n 19 cmake --build %s -j3" % (env, BU), timeout=2400)
    if rc: return False, "U does not build: %s" % [l for l in o.split("\n") if "error" in l][:1]
    rc, o = sh("RPI4_TOOLCHAIN_BIN=%s bash %s/tests/check_usb_worker.sh --objs %s/CMakeFiles/aminds_rpi4_boot.dir %s/aminds_rpi4_boot.elf" % (TC, S, BU, BU))
    fl = fails_of(o)
    return rc == 0, (fl[0][:150] if fl else "U-ELF exit %d" % rc)
K = {"T-ENUM": tenum(), "T-ENC-U": tenc, "T-INTV": tintv, "T-CELLS": tcells, "T-BOOT": tboot, "T-READ2": tread, "T-REF2": tref,
     "T-STRUCT-U (a)": rowcheck("bash %s/check_usbh_structure.sh --root %s" % (H, S), "(a)", "T-STRUCT-U"),
     "U-SRC": usrc, "U-ELF": uelf, "R8": rowcheck("bash %s/tests/check_smp_release.sh" % S, "R8", "check_smp_release"),
     "B12": rowcheck("bash %s/tests/check_smp_barrier.sh" % S, "B12", "check_smp_barrier")}
for sc in ("N1", "N2", "N3", "N7", "N8", "N10", "N12", "N13twice", "N13hubdis", "N13ped", "N19", "N19dq", "N20", "N23cnr", "N24race", "N28", "N29",
           "N29stall", "N30", "N31", "N32", "N33a", "N33c", "N33d", "N33e", "N33h", "N33i", "N33l", "N33m", "N33n", "N33o", "N34", "N1wake",
           "N36", "N37", "N38", "N38u", "N40", "N41", "N42", "N43", "N44", "N45", "N46", "N47", "N48", "N49"):
    K["T-ENUM " + sc] = tenum(sc)
def edit(rel, old, new, count=1):
    p = os.path.join(S, rel); s = open(p, encoding="utf-8").read()
    n = s.count(old)
    if n != count: raise ValueError("%s: the edit applies %d time(s), want %d: %r" % (rel, n, count, old[:70]))
    open(p, "w", encoding="utf-8").write(s.replace(old, new))
def edits(*e):
    def f():
        for x in e: edit(*x)
    return f
D = "src/hal/rpi4/"
XH, EN, HU, WK, HH, UB, MA, CL, EE = D + "usb_xhci.c", D + "usb_enum.c", D + "usb_hub.c", D + "usb_worker.c", D + "usb_host.h", D + "usb_boot.c", D + "main.c", D + "usb_cells.h", D + "smp_entry.S"
RD = "releases/R0568_USB_Enumeration/tests/target/read_s2.py"
CM = D + "CMakeLists.txt"
def k35():
    rel = "releases/R0568_USB_Enumeration/tests/host/declared/src__hal__rpi4__mmu.c.patch"
    p = os.path.join(S, rel); old = hashlib.sha256(open(p, "rb").read()).hexdigest()
    L = open(p, encoding="utf-8").read().split("\n")
    i = next(n for n, l in enumerate(L) if l.startswith("+#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)"))
    del L[i]
    open(p, "w", encoding="utf-8").write("\n".join(L))
    new = hashlib.sha256(open(p, "rb").read()).hexdigest()
    edit("tests/r0542_frozen_view.py", '"src/hal/rpi4/mmu.c": "%s"' % old, '"src/hal/rpi4/mmu.c": "%s"' % new)   # re-pinned: only the patch is short
DQ = "    usbh_cmd_simple(T_SETTRDQ, usbh_ring_enq_pa(&p->r) | p->r.cyc, d->id, p->dci, 0u);"
M = [   # (id, what, mutation, killers)
 ("K1", "usbh_hw_clean of a command TRB removed", edits((XH, "    usbh_hw_clean(usbh_pg(USBH_PG_CR), USBH_RING_TRBS * USBH_TRB_BYTES);\n    S.cmd_busy = 1u;", "    S.cmd_busy = 1u;")), ["T-ENUM N1"]),
 ("K2", "usbh_hw_civac before the event reads removed", edits((XH, "        usbh_hw_civac(er + i * 4u, USBH_TRB_BYTES);\n        for (k = 0u; k < 4u; k++) {\n            a[k]", "        for (k = 0u; k < 4u; k++) {\n            a[k]")), ["T-ENUM N1"]),
 ("K3", "the Input Context's clean removed before its command", edits((EN, "    usbh_hw_clean(usbh_pg(usbh_spg(ws, USBH_SPG_IN)), 33u * S.ctxsz);", "    /* K3 */")), ["T-ENUM N1"]),
 ("K4", "the IN buffer's civac before the doorbell removed", edits((EN, "        usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)) + USBH_BUF_CTL / 4u, wlen);   /* the IN buffer civac'd BEFORE the doorbell */", "        /* K4 */")), ["T-ENUM N1"]),
 ("K5", "the civac of the Output Slot Context before E7's read removed", edits((XH, "    usbh_hw_civac(c, 64u);\n    *dw0 = c[0];", "    *dw0 = c[0];")), ["T-ENUM N1"]),
 ("K6", "the hub order: GetHubDescriptor before SET_CONFIGURATION", edits((HU, "usbh_hreq(ws, 1u, RT_H2D_STD_DEV, RQ_SET_CONFIGURATION, d->cfgval, 0u, 0u);   /* slot Addressed",
     "usbh_hreq(ws, 1u, RT_D2H_CLS_DEV, RQ_GET_DESCRIPTOR, DT_HUB << 8, 0u, HUB_DESC_LEN);   /* slot Addressed")), ["T-ENUM N1"]),
 ("K7", "the hub fields left out of the first Configure Endpoint (as if set by Evaluate Context after it)", edits((EN, "    sc[0] = usbh_slot_dw0(d->route, d->sctx, hubf, 0u, entries);", "    sc[0] = usbh_slot_dw0(d->route, d->sctx, 0u, 0u, entries);")), ["T-ENUM N1"]),
 ("K8", "Parent Hub Slot ID left 0 for LS/FS children", edits((EN, "    sc[2] = usbh_slot_dw2(d->tt_id, d->tt_port,", "    sc[2] = usbh_slot_dw2(0u, d->tt_port,")), ["T-ENUM N1"]),
 ("K9", "the Route String's field shifted one tier", edits((XH, "    return (parent_route | (port & 0xFu) << (4u * parent_depth)) & SC_ROUTE_MASK;", "    return (parent_route | (port & 0xFu) << (4u * (parent_depth + 1u))) & SC_ROUTE_MASK;")), ["T-ENUM N1", "T-ENC-U"]),
 ("K10", "the token taken after the port reset (E3) instead of before it", edits((EN, "    case EN_BEGIN:                                       /* E1a: the token BEFORE the reset (C-2) */\n        S.token = 1u;",
     "    case EN_BEGIN:                                       /* E1a: the token BEFORE the reset (C-2) */"),
     (EN, "    case EN_E3:                                          /* E4: Enable Slot */\n        C.phase = EN_E4;", "    case EN_E3:                                          /* E4: Enable Slot */\n        S.token = 1u;\n        C.phase = EN_E4;")), ["T-ENUM N32"]),
 ("K11", "the debounce removed", edits((EN, "        h->deb_end = now + usbh_ms(USBH_DEBOUNCE_MS);", "        h->deb_end = now;")), ["T-ENUM N10"]),
 ("K12", "the TT quirk removed", edits((EN, "    usbh_ring_commit(&d->ep0, defer);\n    tt_quirk(d);", "    usbh_ring_commit(&d->ep0, defer);\n    (void)tt_quirk;")), ["T-ENUM N8"]),
 ("K13", "the cycle state taken from the Output Endpoint Context in Set TR Dequeue", edits((EN, DQ, "    usbh_cmd_simple(T_SETTRDQ, usbh_ring_enq_pa(&p->r) | (usbh_ctx(ws, 0u, p->dci)[2] & 1u), d->id, p->dci, 0u);")), ["T-ENUM N12"]),
 ("K14", "a dequeue pointer set to a Link TRB (the wrap deferred to the next put)", edits((XH, "    uint64_t pa = usbh_ring_enq_pa(r);\n\n    p[i * 4u + 0u] = t[0];",
     "    uint64_t pa;\n\n    if (i == USBH_LINK_IDX) { p[USBH_LINK_IDX * 4u + 3u] = (p[USBH_LINK_IDX * 4u + 3u] & ~TRB_CYCLE) | c; i = 0u; c ^= 1u; }\n    pa = usbh_pg_pa(r->pg) + (uint64_t)i * USBH_TRB_BYTES;\n    p[i * 4u + 0u] = t[0];"),
     (XH, "    i++;\n    if (i == USBH_LINK_IDX) {\n        p[USBH_LINK_IDX * 4u + 3u]", "    i++;\n    if (0) {\n        p[USBH_LINK_IDX * 4u + 3u]")), ["T-ENUM N19dq"]),
 ("K15", "a TRB written into the upper half of a ring page", edits((HH, "#define USBH_LINK_IDX    127u", "#define USBH_LINK_IDX    200u")), ["T-ENUM N19"]),
 ("K16", "ERDP written after every poll, empty or not", edits((XH, "    if (n != 0u) {\n        usbh_wr64(S.ir + XI_ERDP_LO", "    if (1) {\n        usbh_wr64(S.ir + XI_ERDP_LO")), ["T-ENUM N1"]),
 ("K17", "the consumer cycle not toggled at the event ring's wrap", edits((XH, "            i = 0u;\n            S.er.cyc ^= 1u;", "            i = 0u;")), ["T-ENUM N19"]),
 ("K18", "SET_CONFIGURATION(0) sent to a hub after its failed Configure Endpoint", edits((HU, "                d->cfg_failed = 1u;\n                usbh_hub_abandon_tree(ws, 3u, o->code);",
     "                d->cfg_failed = 1u;\n                usbh_ctl_begin(0u, ws, RT_H2D_STD_DEV, RQ_SET_CONFIGURATION, 0u, 0u, 0u);\n                usbh_hub_abandon_tree(ws, 3u, o->code);")), ["T-ENUM N31"]),
 ("K19", "the PORTSC write without the PRESERVE mask", edits((XH, "(v & PS_PRESERVE) | intended);", "v | intended);")), ["T-ENUM N7", "T-ENUM N3"]),
 # [K20 re-cut at Gate 3 on A2: the removal's loop runs over USBH_PIPES (four rings, A2.3); before it "k < 2u"]
 ("K20", "Disable Slot before Stop Endpoint on removal", edits((EN, "        for (k = 0u; k < USBH_PIPES; k++) {\n            if (d->p[k].dci != 0u && d->p[k].armed) {", "        for (k = USBH_PIPES; k < USBH_PIPES; k++) {\n            if (d->p[k].dci != 0u && d->p[k].armed) {")), ["T-ENUM N3"]),
 ("K21", "the late check removed", edits((XH, "        if (ws == USBH_NONE8 || !S.s[ws].used) {\n            S.late++;\n            return;\n        }", "        if (ws == USBH_NONE8) {\n            return;\n        }")), ["T-ENUM N20"]),
 ("K22", "the R/S guard removed (USBCMD written with CNR stuck)", edits((XH, "    } else if ((sts = usbh_hw_rd32(S.xb + S.op + XO_USBSTS)) == 0xFFFFFFFFu || (sts & STS_CNR) != 0u) {\n        rs = 1u;",
     "    } else if (0) {\n        (void)sts; rs = 1u;")), ["T-ENUM N23cnr"]),
 ("K23", "the 64 us floor removed", edits((WK, "    if (now - S.last_poll < usbh_us(USBH_POLL_FLOOR_US) && S.polls != 0u) {", "    if (0) {")), ["T-ENUM N1wake"]),
 ("K24", "the step polling MMIO (USBSTS) every poll", edits((WK, "    if (S.phase != USB_ST_DEAD && now - S.last_sec >= S.freq) {", "    if (S.phase != USB_ST_DEAD) {")), ["T-ENUM N1"]),
 ("K25", "the report descriptor asked again after rd=dropped", edits((EN, "        if (usbh_dropped((uint32_t)d->vid << 16 | d->pid)) {", "        if (0) {")), ["T-ENUM N2"]),
 ("K26", "a TEST_MODE SET_FEATURE built for a device", edits((EN, "        usbh_ctl_req(ws, 14u, RT_H2D_STD_DEV, RQ_SET_CONFIGURATION, d->cfgval, 0u, 0u);", "        usbh_ctl_req(ws, 14u, RT_H2D_STD_DEV, RQ_SET_FEATURE, 2u, 0u, 0u);", 2)), ["T-ENUM N1"]),
 ("K27", "the core-3 branch in smp_idle before the core-2 branch", edits((EE, "    cmp     x21, #2\n    b.eq    smp_flip_worker\n#endif\n#ifdef AM_CORES_USB\n", "#endif\n#ifdef AM_CORES_USB\n    cmp     x21, #2\n    b.eq    smp_flip_worker\n")), ["U-SRC"]),
 ("K28", "a call of uart0_puts in usb_hub.c", edits((HU, "static void usbh_hub_abandon_tree(uint32_t ws, uint32_t step, uint32_t cc)\n{", "void uart0_puts(const char *s);\nstatic void usbh_hub_abandon_tree(uint32_t ws, uint32_t step, uint32_t cc)\n{\n    uart0_puts(\"\");")), ["U-SRC"]),
 ("K29", "the drain not checking uart0_tx_room", edits((UB, "        if (spent + n > USB0_DRAIN_BYTES || usb0_hw_tx_room() < USB0_ROOM_RESERVE + n) {", "        if (spent + n > USB0_DRAIN_BYTES) {")), ["T-CELLS"]),
 ("K30", "the reader judging zero joystick reports as PASS", edits((RD, "    zero = [names[i] for i in three if count(i) == 0]", "    zero = []")), ["T-READ2"]),
 ("K31", "the reader ignoring WARNING flip-mbox", edits((RD, 'r"WARNING (?:flip[-\\w]*|smp: core 3)', 'r"WARNING (?:smp: core 3)')), ["T-READ2"]),
 ("K32", "the reader accepting a replug with zero reports after it", edits((RD, '    row("T5", "PASS" if re_ and rn > 0 else "FAIL"', '    row("T5", "PASS" if re_ else "FAIL"')), ["T-READ2"]),
 ("K33", "the reader treating rule L as a criterion without --cck DIFFERS", edits((RD, '    if cck == "DIFFERS": row("L"', '    if True: row("L"')), ["T-READ2"]),
 ("K34", "R0568-1 removed", edits((CM, 'if(AMINDS_USB_HOST AND AMINDS_USB_PROBE)                                             # R0568-1\n    message(FATAL_ERROR', 'if(0)\n    message(FATAL_ERROR')), ["T-REF2"]),
 ("K35", "R0568's declared mmu.c patch one line short (re-pinned)", k35, ["R8", "B12"]),
 ("K36", "usb_boot_run reading XB once (a capability read on core 0)", edits((UB, "    if (!usb0_b1_b4()) {\n        return;\n    }", "    if (!usb0_b1_b4()) {\n        return;\n    }\n    (void)usbp_hw_rd32(PCIE_RPI4_OUT_CPU);")), ["T-BOOT"]),
 ("K37", "g_usb_ctx filled after smp_rpi4_release_all", edits((MA, "    g_usb_ctx.cells = (uint64_t)(uintptr_t)&g_usb_cells;\n", ""),
     (MA, "    smp_rpi4_release_all();     /* R0535 (ADR-0074 D2): cores 1-3, after mmu_enable and never before (I2) */\n", "    smp_rpi4_release_all();     /* R0535 (ADR-0074 D2): cores 1-3, after mmu_enable and never before (I2) */\n#ifdef AM_CORES_USB\n    g_usb_ctx.cells = (uint64_t)(uintptr_t)&g_usb_cells;\n#endif\n")), ["T-STRUCT-U (a)"]),
 ("K38", "the second civac of the event double-read removed", edits((XH, "        usbh_hw_civac(er + i * 4u, USBH_TRB_BYTES);\n        for (k = 0u; k < 4u; k++) {\n            b[k]", "        for (k = 0u; k < 4u; k++) {\n            b[k]")), ["T-ENUM N28"]),
 ("K39", "core 0's disable on a latched core-3 fault removed", edits((UB, "        if (!usb0.disable_due && usb0_hw_core3_fault()) {   /* (c) */", "        if (0) {   /* (c) */")), ["T-BOOT"]),
 ("K40", "core 0's disable on a frozen poll counter removed", edits((UB, "                if (!usb0.disable_due && usb0.polls_same >= USB0_STALL_LINES) {", "                if (0) {")), ["T-BOOT"]),
 ("K41", "core 0's disable written with the link down", edits((UB, "    if (!pcie_rpi4_link_up()) {\n        if (!usb0.pending_printed || usb0.pending_link != 0) {", "    if (0) {\n        if (!usb0.pending_printed || usb0.pending_link != 0) {")), ["T-BOOT"]),
 ("K42", "the reader never returning VOID", edits((RD, "    if void and len(void) == len([f for f in fails if f in PARTS]) and all(f in PARTS for f in fails):", "    if False:")), ["T-READ2"]),
 ("K42b", "the reader always returning VOID on a failure", edits((RD, "    if void and len(void) == len([f for f in fails if f in PARTS]) and all(f in PARTS for f in fails):", "    if fails:")), ["T-READ2"]),
 ("K43", "ClearTTBuffer removed from the control pipe reset", edits((EN, "                if (i == 0u && d->tt_id != 0u) {", "                if (0) {")), ["T-ENUM N29"]),
 ("K44", "ClearFeature(ENDPOINT_HALT) sent only after a Stall", edits((EN, "    case EP_RESET:                                       /* ClearFeature(ENDPOINT_HALT) to the device: its toggle (C-1) */\n        C.phase = EP_CF;",
     "    case EP_RESET:                                       /* ClearFeature(ENDPOINT_HALT) to the device: its toggle (C-1) */\n        if (C.aux != CC_STALL) {\n            C.phase = EP_DQ;\n" + DQ + "\n            return;\n        }\n        C.phase = EP_CF;")), ["T-ENUM N30"]),
 ("K45", "USB_CNTKCTL_CLR_EVNTIS set to 0x10000 in usb_cells.h", edits((CL, "#define USB_CNTKCTL_CLR_EVNTIS 0x20000", "#define USB_CNTKCTL_CLR_EVNTIS 0x10000")), ["T-ENC-U", "U-ELF"]),
 ("K45b", "the bic of USB_CNTKCTL_CLR_EVNTIS deleted from smp_usb_worker.S", edits((D + "smp_usb_worker.S", "    bic     x0, x0, #USB_CNTKCTL_CLR_EVNTIS\n", "")), ["U-ELF"]),
 ("K46", "-fno-jump-tables removed from the four units' flags", edits((CM, '        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-jump-tables;-fno-tree-switch-conversion")', '        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-tree-switch-conversion")')), ["U-ELF"]),
 # [K46b: the units hold no value-returning switch today, so the flag's removal alone changes no object (found when K46b survived its first
 #  run); the mutant therefore also gives usb_xhci.c the value-returning switch the spec's row presupposes, which the flag exists to keep
 #  out of .rodata]
 ("K46b", "-fno-tree-switch-conversion removed from a unit holding a value-returning switch", edits((CM, '        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-jump-tables;-fno-tree-switch-conversion")', '        COMPILE_OPTIONS "-fno-lto;-mno-outline-atomics;-fno-jump-tables")'),
     (XH, "int usbh_mfindex_ok(uint32_t mfindex)", "uint32_t usbh_k46b(uint32_t x);\nuint32_t usbh_k46b(uint32_t x)\n{\n    switch (x) {\n    case 0u: return 7u;\n    case 1u: return 19u;\n    case 2u: return 23u;\n    case 3u: return 41u;\n    case 4u: return 53u;\n    case 5u: return 61u;\n    case 6u: return 83u;\n    case 7u: return 97u;\n    default: return 0u;\n    }\n}\n\nint usbh_mfindex_ok(uint32_t mfindex)")), ["U-ELF"]),
 ("K46c", "a local uint32_t t[12] = {...} added to usb_enum.c", edits((EN, "static uint32_t usbh_buf16(uint32_t ws, uint32_t off)\n{",
     "static uint32_t usbh_buf16(uint32_t ws, uint32_t off)\n{\n    uint32_t t[12] = { 3u, 1u, 4u, 1u, 5u, 9u, 2u, 6u, 5u, 3u, 5u, 8u };\n    if (off > 4000u) return t[off % 12u];")), ["U-SRC", "U-ELF"]),
 ("K46d", "a local struct of 64 bytes = {0} added to usb_hub.c", edits((HU, "static void usbh_hub_abandon_tree(uint32_t ws, uint32_t step, uint32_t cc)\n{",
     "static void usbh_hub_abandon_tree(uint32_t ws, uint32_t step, uint32_t cc)\n{\n    struct { uint32_t w[16]; } z = {0};\n    volatile uint32_t sink = z.w[ws & 15u]; (void)sink;")), ["U-SRC", "U-ELF"]),
 ("K47", "the port disable removed from an abandonment that holds the token", edits((EN, "    if (S.token) {\n        if ((C.pref & USBH_PREF_HUB) == 0u) {", "    if (0) {\n        if ((C.pref & USBH_PREF_HUB) == 0u) {")), ["T-ENUM N13twice"]),
 ("K48", "core 0's stall trigger not restricted to start == 1", edits((UB, '        usbp_hw_puts(" usb: st=none dev=0 hub=0 ev=0 cmd=0 err=0 lost=0 late=0 polls=0 ttq=0 stk=0 x=-");',
     '        usbp_hw_puts(" usb: st=none dev=0 hub=0 ev=0 cmd=0 err=0 lost=0 late=0 polls=0 ttq=0 stk=0 x=-");\n        if (++usb0.polls_same >= USB0_STALL_LINES && !usb0.disable_due) { usb0.disable_due = 1; usb0.why = "stalled"; }')), ["T-BOOT"]),
 ("K49", "a torn stat read counted as equal", edits((UB, '            usbp_hw_puts(" usb: torn");', '            usbp_hw_puts(" usb: torn");\n            usb0.polls_same++;')), ["T-BOOT"]),
 ("K50", "ClearTTBuffer skipped on a control STALL", edits((EN, "                if (i == 0u && d->tt_id != 0u) {", "                if (i == 0u && d->tt_id != 0u && o->code != CC_STALL) {")), ["T-ENUM N29stall"]),
 ("K51", "the reader VOIDing on a whole hypothesis (H11 refuted by MaxPorts voids C1)", edits((RD, '        if cond == "MaxSlots>=8": v = val("H11", "slots"); return v is not None and int(v) >= 8', '        if cond == "MaxSlots>=8": return s == "CONFIRMED"')), ["T-READ2"]),
 ("K52", "the waiter of an aborted command failed although its own Success completion arrived", edits((XH, "        if (S.cmd_busy && pa == S.cmd_pa) {\n            S.cmd_busy = 0u;", "        if (S.cmd_busy && pa == S.cmd_pa) {\n            uint32_t k52 = S.abort_on;\n            S.cmd_busy = 0u;"),
     (XH, "            usbh_enum_cce(cc, EV_SLOT(t[3]), pa);", "            usbh_enum_cce(k52 ? CC_CMD_ABORTED : cc, EV_SLOT(t[3]), pa);")), ["T-ENUM N24race"]),
 ("K53", "the V table not closed (C2 on none, T1 without C1's parts)", edits((RD, '"C2": ["C1"], "T1": ["C1", "H12.USB2-protocol-present", "H15"]', '"C2": [], "T1": ["H12.USB2-protocol-present", "H15"]')), ["T-READ2"]),
 ("K54", "a failed hub-port disable releasing the token anyway", edits((HU, "        /* the disable failed after its retry: the hub and its subtree abandoned, the hub's own upstream port disabled */\n        hw = o->ws;",
     "        /* the disable failed after its retry: the hub and its subtree abandoned, the hub's own upstream port disabled */\n        usbh_enum_finish();\n        return 1;\n        hw = o->ws;")), ["T-ENUM N13hubdis"]),
 ("K54b", "a root port's PED not read back", edits((EN, "            v = usbh_portsc(C.pref);\n            if ((v & PS_PED) != 0u) {", "            v = 0u;\n            if ((v & PS_PED) != 0u) {")), ["T-ENUM N13ped"]),
 ("K55", "core 0's disable latched at B7's Command write (revision 4's rule)", edits((UB, "    usb0.notified = 1;                                   /* A1.1: BEFORE the first usb0_prop, whatever its reply */\n", ""),
     (UB, "    cmd0_done = 1;\n", "    cmd0_done = 1;\n    usb0.notified = 1;\n")), ["T-BOOT"]),
 ("K56", "B7's pre-sizing Command 0 write skipped", edits((UB, "    if (!cfg_wr(PCIE_RPI4_CFG_CMD, 0u) || !cfg_rd(PCIE_RPI4_CFG_CMD, &cmd0_r)) {", "    if (!cfg_rd(PCIE_RPI4_CFG_CMD, &cmd0_r)) {")), ["T-BOOT"]),
 ("K57", "W5's 480 Mb/s requirement removed (a 10h set with none takes its first dword)", edits((XH, "    if (!next_nonzero || psic > 3u || !haspast) {", "    o->why = 0u;\n    o->hs = PSI_PSIV(d10[0]);\n    o->at = 10u;\n    return;\n    if (!next_nonzero || psic > 3u || !haspast) {")), ["T-ENUM N33a"]),
 ("K58", "the PSI dwords read from 0Ch", edits((HH, "#define XP_PSI_OFF       0x10u", "#define XP_PSI_OFF       0x0Cu")), ["T-ENUM N1"]),
 ("K59", "LS/FS Slot Context Speed written as the HS PSIV", edits((HU, "        usbh_enum_after_reset(USBH_SPD_LS, S.spd_ls);", "        usbh_enum_after_reset(USBH_SPD_LS, S.spd_hs);"), (HU, "        usbh_enum_after_reset(USBH_SPD_FS, S.spd_fs);", "        usbh_enum_after_reset(USBH_SPD_FS, S.spd_hs);")), ["T-ENUM N1", "T-ENC-U"]),
 ("K60", "A1.3.3's LS/FS guard removed", edits((XH, "    return PSI_PSIV(d) == SPD_ID_FS || PSI_PSIV(d) == SPD_ID_LS || r == PSI_FS_RATE || r == PSI_LS_RATE;", "    return PSI_PSIV(d) == SPD_ID_FS || PSI_PSIV(d) == SPD_ID_LS || (r == 0u && r != 0u);")), ["T-ENUM N33d"]),
 ("K61", "E2's root-port speed check removed", edits((EN, "            if (k != S.spd_hs) {                         /* A1.3.4: the root-port speed must be W5's HS PSIV */", "            if (0) {                         /* A1.3.4: the root-port speed must be W5's HS PSIV */")), ["T-ENUM N34"]),
 ("K62", "the psi record written after W5's checks", edits((XH, "                    if (sel.why != 0u) {\n                        return usbh_fail_start(sel.why);\n                    }\n                    S.spd_hs = sel.hs;", "                    S.spd_hs = sel.hs;"),
     (XH, "                    usbh_log(USBH_REC_PSI, USBH_NONE8,", "                    if (sel.why != 0u) {\n                        return usbh_fail_start(sel.why);\n                    }\n                    usbh_log(USBH_REC_PSI, USBH_NONE8,")), ["T-ENUM N33a"]),
 ("K63", "the PSI read not bounded by the capability's extent", edits((XH, "                    if (nx != 0u && XP_PSI_OFF + 4u * psic > 4u * nx) {", "                    if (0) {")), ["T-ENUM N33e"]),
 ("K64", "the reader reading H31 CONFIRMED on the signature capture", edits((RD, '    if sig: row("H31", "INFO", "H20/H31 NOT SEPARABLE")', '    if False: pass')), ["T-READ2"]),
 ("K65", "the reader's G1 rejecting the revision-5 bar0 line", edits((RD, '    (10, r"boot bar0 cmd0=%s/%s pcie=(?:%s|-) size=(?:%s|-) cmd=(?:%s|-)" % ((H8,) * 5)),', '    (10, r"boot bar0 cmd=(?:%s|-)" % H8),')), ["T-READ2"]),
 ("K66", "usb_boot_run continuing after pcie_rpi4_reset's released = 0", edits((UB, "    if (!rs.released) {\n        usb0_fail(\"bridge reset\");", "    if (0) {\n        usb0_fail(\"bridge reset\");")), ["T-BOOT"]),
 ("K67", "S0 restored to revision 4's seven reads before S1", edits((UB, '    usb0_marker(1u, "reset");                            /* S1', '    for (i = 0u; i < USB0_S1R_N; i++) {\n        (void)pcie_rpi4_rd(usb0_s1r_off[i]);\n    }\n    usb0_marker(1u, "reset");                            /* S1')), ["T-BOOT"]),
 ("K68", "A1.3.3 (ii)'s PSIV 1/2 guard removed", edits((XH, "    return PSI_PSIV(d) == SPD_ID_FS || PSI_PSIV(d) == SPD_ID_LS || r == PSI_FS_RATE || r == PSI_LS_RATE;", "    return r == PSI_FS_RATE || r == PSI_LS_RATE;")), ["T-ENUM N33h", "T-ENUM N33i"]),
 ("K69", "the notify flag set only on a recognised reply", edits((UB, "    usb0.notified = 1;                                   /* A1.1: BEFORE the first usb0_prop, whatever its reply */\n", ""),
     (UB, "    *recognised = (code == USB0_MBOX_SUCCESS) && ((tagw & USB0_TAG_RESP) != 0u);\n", "    *recognised = (code == USB0_MBOX_SUCCESS) && ((tagw & USB0_TAG_RESP) != 0u);\n    if (*recognised) {\n        usb0.notified = 1;\n    }\n")), ["T-BOOT"]),
 ("K70", "the reader keying H31 on dev records, not addr records", edits((RD, '            a = next((x for x in seg if x["type"] == "addr"), None)', '            a = next((x for x in seg if x["type"] == "dev"), None)')), ["T-READ2"]),
 ("K71", "the 14h reading removed (draft 3's DEAD)", edits((XH, "    if (!next_nonzero || psic > 3u || !haspast) {", "    if (1) {")), ["T-ENUM N33c"]),
 ("K72", "the 14h reading taken with Next = 0", edits((XH, "                    if (psic < 4u && nx != 0u && a + 4u <= 4u * (uint64_t)nx) {", "                    if (psic < 4u) {"),
     (XH, "    if (!next_nonzero || psic > 3u || !haspast) {", "    if (psic > 3u || !haspast) {")), ["T-ENUM N33l"]),
 ("K73", "the guards (ii), (iii) not applied to the 14h reading", edits((XH, "    for (i = 0u; i < n; i++) {\n        if (usbh_psi_guard_bad(r14[i])) {\n            return;\n        }\n    }\n", "")), ["T-ENUM N33m"]),
 ("K74", "the reader reading H30 CONFIRMED on at=14", edits((RD, '        if psi["psic"] == "1" and sym480 and psi["hs"] == "3" and psi["at"] == "10":', '        if psi["psic"] == "1" and psi["hs"] == "3":')), ["T-READ2"]),
 ("K75", "the withdrawn narrowing: a 10h set that trips (ii) or (iii) is DEAD before 14h is tried", edits((XH, "    if (!next_nonzero || psic > 3u || !haspast) {", "    for (i = 0u; i < psic; i++) {\n        if (usbh_psi_guard_bad(d10[i])) {\n            return;\n        }\n    }\n    if (!next_nonzero || psic > 3u || !haspast) {")), ["T-ENUM N33n"]),
 ("K76", "guard (iii) alone not applied to the 14h reading", edits((XH, "    for (i = 0u; i < n; i++) {\n        if (usbh_psi_guard_bad(r14[i])) {", "    for (i = 0u; i < n; i++) {\n        if (PSI_PSIV(r14[i]) == SPD_ID_FS || PSI_PSIV(r14[i]) == SPD_ID_LS) {")), ["T-ENUM N33o"]),
 # ---- revision 6 (ADR-0090 A2; the delta's B8) ----
 ("K77", "H9r removed (a connected change on a live child only debounces)", edits((EN, "        if (h->child != USBH_NONE8) {\n            if (enabled) {", "        if (0) {\n            if (enabled) {")), ["T-ENUM N36", "T-ENUM N37"]),
 ("K78", "H9r not applied at E15's wait's port read (HB_W_CLR)", edits((HU, "        if ((C.wpc & WPC_CONNECTION) != 0u) {\n            /* H9r at E15's wait's port read", "        if (0) {\n            /* H9r at E15's wait's port read")), ["T-ENUM N36"]),
 ("K79", "E15's STALL behind a TT kept as rd=stall (rule 2 removed)", edits((EN, "        if (o->code == CC_STALL && d->tt_id == 0u) {", "        if (o->code == CC_STALL) {")), ["T-ENUM N36"]),
 ("K80", "rule 2 applied without the TT condition", edits((EN, "        if (o->code == CC_STALL && d->tt_id == 0u) {", "        if (0) {")), ["T-ENUM N41"]),
 ("K81", "rule 2's dropped-list entry omitted", edits((EN, "            usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_DROPPED, C.rdcc, 0u, 0u, 0u);\n            usbh_drop_add((uint32_t)d->vid << 16 | d->pid);",
     "            usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_DROPPED, C.rdcc, 0u, 0u, 0u);")), ["T-ENUM N36"]),
 ("K82", "rule 2's timeout recorded rd=dropped, not rd=stall", edits((EN, "    usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_STALL, CC_STALL, 0u, 0u, 0u);", "    usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_DROPPED, CC_STALL, 0u, 0u, 0u);")), ["T-ENUM N42"]),
 ("K83", "the arming bound back to two", edits((HH, "#define USBH_PIPES       4u", "#define USBH_PIPES       2u")), ["T-ENUM N38"]),
 ("K84", "the bound five (past the slot's ring pages)", edits((HH, "#define USBH_PIPES       4u", "#define USBH_PIPES       5u")), ["T-ENUM N40"]),
 ("K85", "the epst read without its civac", edits((EN, "            c = usbh_ctx(w, 0u, p->dci);\n            usbh_hw_civac(c, S.ctxsz);", "            c = usbh_ctx(w, 0u, p->dci);")), ["T-ENUM N38u"]),
 ("K86", "epst's EP State read from the Input Context", edits((EN, "            c = usbh_ctx(w, 0u, p->dci);\n            usbh_hw_civac(c, S.ctxsz);", "            c = usbh_ctx(w, 1u, p->dci);\n            usbh_hw_civac(c, S.ctxsz);")), ["T-ENUM N38u"]),
 # [K87 and K95 re-cut after their first run: "k < 0u" and "if (0)" made the units fail to compile (-Werror: -Wtype-limits, an unused
 #  parameter), a vacuous kill; each now plants the omission in a form that compiles]
 ("K87", "the ifx record omitted", edits((EN, "    if (d->is_hub) {\n        return;                                          /* ifx: non-hub devices only", "    if (1) {\n        return;                                          /* ifx: non-hub devices only")), ["T-ENUM N40"]),
 ("K88", "the reader accepting a capture without --kbd", edits((RD, '    if kbd not in ("si", "no"):\n        print("usage: --kbd required', '    if False:\n        print("usage: --kbd required')), ["T-READ2"]),
 ("K89", "the reader reading H33 CONFIRMED without the reset, the new addr and the dev record that follow", edits((RD, '            if rst and ad and same: res.append(("CONFIRMED"', '            if True: res.append(("CONFIRMED"')), ["T-READ2"]),
 ("K90", "the reader reading H35 'no TD completed' from one snapshot, not two", edits((RD, '        elif len(late) < 2: row("H35", "NOT-REACHED"', '        elif len(late) < 1: row("H35", "NOT-REACHED"'),
     (RD, '            a, b = slot_snap(kb["slot"], late[-2]), slot_snap(kb["slot"], late[-1])', '            a, b = slot_snap(kb["slot"], late[-1]), slot_snap(kb["slot"], late[-1])')), ["T-READ2"]),
 ("K91", "the slot-free J_ENUM omitted", edits((EN, "        if (h->conn && !h->deb && !h->queued && h->child == USBH_NONE8) {\n            h->queued = 1u;                              /* the debounce's end is one-shot",
     "        if (0) {\n            h->queued = 1u;                              /* the debounce's end is one-shot")), ["T-ENUM N43"]),
 ("K92", "H9r not applied at root ports", edits((XH, "            usbh_port_change(port, (v & PS_CCS) != 0u, (v & PS_PED) != 0u, v & 0xFFFFu, v >> 16);", "            usbh_port_change(port, (v & PS_CCS) != 0u, 1u, v & 0xFFFFu, v >> 16);")), ["T-ENUM N44"]),
 ("K93", "the late-drop dropped-list entry omitted (A2-vii)", edits((EN, "            usbh_drop_add((uint32_t)d->vid << 16 | d->pid);   /* the late drop (THE SESSION'S CHOICE (A2-vii)) */", "            /* K93 */")), ["T-ENUM N45"]),
 ("K94", "the mpsmax check removed", edits((EN, "                if (mps > USBH_BUF_AREA) {               /* above the 512-byte report area", "                if (0) {               /* above the 512-byte report area")), ["T-ENUM N46"]),
 ("K95", "H9r without its PORT_ENABLE condition", edits((EN, "            if (enabled) {\n                /* H9r, enabled:", "            if (enabled && 0) {\n                /* H9r, enabled:")), ["T-ENUM N47"]),
 ("K96", "the idempotence guard not extended to the running J_REMOVE", edits((EN, "    return usbh_job_queued(J_REMOVE, ws, 0u) || (C.kind == J_REMOVE && C.ws == ws);", "    return usbh_job_queued(J_REMOVE, ws, 0u);")), ["T-ENUM N48"]),
 ("K97", "the reader reading H32 CONFIRMED without cc=6", edits((RD, '        elif h["rd"] == "dropped" and h["rdcc"] != "6": row("H32", "INFO", "drop not as STALL', '        elif False: row("H32", "INFO", "drop not as STALL')), ["T-READ2"]),
 ("K98", "the reader requiring an unmoved deq for 'no TD completed'", edits((RD, '            notd = dcis and all(k in a and k in b and all(x[k]["st"] == "1" and x[k]["n"] == "0" and x[k]["enq"] == "1" for x in (a, b)) for k in dcis) and not errs',
     '            notd = dcis and all(k in a and k in b and all(x[k]["st"] == "1" and x[k]["n"] == "0" and x[k]["enq"] == "1" for x in (a, b)) for k in dcis) and not errs and all(a[k]["deq"] == b[k]["deq"] for k in dcis)')), ["T-READ2"]),
 ("K99", "the reader reading H34 from the joystick's witness alone", edits((RD, '    conf = [d for d in fsd if dcount(d) > 0 and not cc36(d)]', '    conf = [d for d in joy if dcount(d) > 0 and not cc36(d)]'),
     (RD, '        if w1cc and w2 == "zero" and mouse_ok:', '        if w1cc and mouse_ok:')), ["T-READ2"]),
 ("K100", "the slot-free J_ENUM queued for every removal, not only H9r's", edits((EN, "    if (d->rule1 && reason == USBH_GONE_DETACH) {        /* ONLY rule 1's removal", "    if (1) {        /* ONLY rule 1's removal")), ["T-ENUM N49"]),
]
# EQUIVALENT MUTANTS, argued in docs/gate3_record.md (section 6): their survival is printed [EQUIV] and is not a failure; a kill is fine too
EQUIV = {"K4": "the CPU never stores to an IN buffer between its zeroing (civac'd) and its transfer, and every read after a completion is "
               "preceded by its own civac: no dirty or stale line can reach the read, with or without the pre-doorbell civac",
         "K10": "the worker runs ONE job at a time (spec 6.6's 'one device past E3 at a time', the record's [CONV]): no second port is reset "
                "before the first job ends or passes E8, wherever the token is taken",
         "K96": "a J_REMOVE queued for a slot whose removal is running ends at once with no record when it runs (usbh_remove_run's first test, "
                "the slot no longer used); it could act only on the slot RE-ALLOCATED before it runs, i.e. behind a J_ENUM queued between the "
                "running removal's start and the second change's read; a change is read during a running J_REMOVE only on a ROOT port (a hub "
                "port's change is read by a J_HUBCHG, which cannot run then: one job at a time), the VL805 and the fake have ONE USB 2 root "
                "port (P2:H12, usb2=1-1), whose child is the removal's own target, so a J_ENUM queued meanwhile names a port of that child's "
                "subtree and is purged at its free (usbh_job_purge, G3-F7): no observable difference in this machine (Gate 3 on A2)"}
def reset():
    subprocess.run(["git", "-C", S, "reset", "-q", "--hard"], check=True)
    subprocess.run(["git", "-C", S, "clean", "-fdq"], check=True)
reset()
if os.environ.get("MUT_PLANT_ONLY") == "1":
    for mid, what, mut, ks in M:
        if ONLY and mid not in ONLY: continue
        reset()
        try: mut(); print("  [PASS] %s plants" % mid)
        except (ValueError, StopIteration) as e: print("  [FAIL] %s cannot plant (%s)" % (mid, e)); sys.exit(3)
    reset(); print("mutate_usbh: every mutant plants"); sys.exit(0)
need = sorted({k for m in M if not ONLY or m[0] in ONLY for k in m[3]})
bad = 0
print("--- the killers on the UNMUTATED clone (each must pass) ---")
for k in need:
    ok, why = K[k]()
    print("  [%s] %s: %s" % ("PASS" if ok else "FAIL", k, why))
    bad += not ok
if bad:
    print("mutate_usbh: %d killer(s) fail on the unmutated clone: no reading" % bad); sys.exit(2)
nk = 0; neq = 0
for mid, what, mut, ks in M:
    if ONLY and mid not in ONLY: continue
    reset()
    try: mut()
    except (ValueError, StopIteration) as e:
        print("  [FAIL] %s %s: cannot plant (%s)" % (mid, what, e)); sys.exit(3)
    res = []
    for k in ks:
        ok, why = K[k]()
        res.append((k, ok, why))
        if not ok: break
    killers = [(k, why) for k, ok, why in res if not ok]
    if killers:
        nk += 1
        print("  [PASS] %s KILLED (%s): %s" % (mid, what, "; ".join("%s: %s" % kw for kw in killers)))
    elif mid in EQUIV:
        print("  [EQUIV] %s survived, an equivalent mutant (%s): %s" % (mid, what, EQUIV[mid]))
        neq += 1
    else:
        print("  [FAIL] %s SURVIVED (%s): %s" % (mid, what, "; ".join(k for k in ks)))
        bad += 1
reset()
n = len([m for m in M if not ONLY or m[0] in ONLY])
print("mutate_usbh: %d of %d mutant(s) killed, %d equivalent (argued)%s" % (nk, n, neq, "" if not bad else ", %d SURVIVED" % bad))
sys.exit(1 if bad else 0)
PY
rc=$?
exit "${rc}"
