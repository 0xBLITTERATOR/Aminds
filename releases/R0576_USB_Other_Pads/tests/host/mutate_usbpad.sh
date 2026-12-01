#!/usr/bin/env bash
#
# mutate_usbpad.sh - R0576 Gate 3, SPEC OP-15.2 / AT-6: THE MUTANTS OF THE NEW CODE (am_hid_select.c and .h, the AM_CORES_USB_PAD lines of usb_ptr.c, usb_enum.c and usb_boot.c), in the form of R0574's
# mutate_usbptr.sh (which it does not edit): each mutant is ONE anchored edit (or a small set) of a SCRATCH COPY of the committed tree (git archive HEAD, extracted outside every work tree; the working
# tree's R0576 tests/ and root CMakeLists.txt are overlaid so a strengthened test is the one that runs; the repository is never touched). Every edit must match EXACTLY once, else the mutant is VACUOUS
# (exit 3); a mutant whose build fails is vacuous too. Killers: R0576's host tests (ctest): T-SEL, T-PROJ, T-CPRO-EQ, T-PADREP-X, T-RECV, the model cross-check, T-PADGLUE, T-WIRE-PAD, T-CELLS-PA,
# the reader against the printer, and R0574's T-PTR, T-PTT, T-WIRE-P, T-KBD-R, T-CELLS-R re-run with the option. The K9 mutants of section 14 are check_usb_worker.sh's --selftest (90 of 90), not here.
# First every killer runs on the UNMUTATED scratch tree and must pass. A survivor is a FAIL of this script (it is argued in docs/gate3/mutants_run*.txt, or a test is strengthened and the mutant re-run).
# Usage: bash mutate_usbpad.sh <repo-root> [label ...]       R0576_MUT_DIR scratch (default /home/francesco/aminds-build/r0576-mut; outside <repo-root>); MUT_PLANT_ONLY=1 plants and resets only.
# exit 0 iff every mutant is killed; 1 on a survivor; 2 on a setup failure; 3 on a vacuous mutant.
set -u
export LC_ALL=C
SRC="$(cd "${1:?usage: mutate_usbpad.sh <repo-root> [label ...]}" && pwd)"; shift
ONLY="$*"
W="${R0576_MUT_DIR:-/home/francesco/aminds-build/r0576-mut}"
case "${W}" in "${SRC}"/*) echo "[FAIL] the scratch directory is inside the tree"; exit 2;; esac
mkdir -p "${W}"; export TMPDIR="${W}/tmp"; mkdir -p "${TMPDIR}"
TREE="${W}/tree"
[ -e "${TREE}" ] && rm -r "${TREE}"
mkdir -p "${TREE}"
(cd "${SRC}" && git archive HEAD | tar -x -C "${TREE}") || exit 2
cp -a "${SRC}/releases/R0576_USB_Other_Pads/tests/." "${TREE}/releases/R0576_USB_Other_Pads/tests/" || exit 2
cp "${SRC}/CMakeLists.txt" "${TREE}/CMakeLists.txt" || exit 2
find "${TREE}" -type f -exec touch {} +
echo "=== mutate_usbpad.sh: scratch tree ${TREE} ($(cd "${SRC}" && git rev-parse --short HEAD) + the working tree's R0576 tests/ and root CMakeLists.txt), host build ${W}/hb ==="
export R0576_TREE="${TREE}" R0576_W="${W}" R0576_ONLY="${ONLY}"
exec python3 -I -B - <<'PY'
import os, subprocess, sys
T = os.environ["R0576_TREE"]; W = os.environ["R0576_W"]; ONLY = os.environ.get("R0576_ONLY", "").split()
PLANT = os.environ.get("MUT_PLANT_ONLY") == "1"
HB = os.path.join(W, "hb")
env = dict(os.environ)
def sh(cmd, timeout=3000):
    try:
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True, env=env, timeout=timeout)
        return r.returncode, (r.stdout + r.stderr)
    except subprocess.TimeoutExpired:
        return 124, "timeout"
def rd(p): return open(os.path.join(T, p), encoding="utf-8", errors="surrogateescape").read()
def wr(p, t): open(os.path.join(T, p), "w", encoding="utf-8", errors="surrogateescape").write(t)
def once(p, old, new):
    t = rd(p); n = t.count(old)
    if n != 1: return "VACUOUS (%d matches of %r in %s)" % (n, old[:70], p)
    wr(p, t.replace(old, new)); return None
def edits(*e):
    def f():
        for x in e:
            r = once(*x)
            if r: return r
        return None
    return f
D = "src/hal/rpi4/"
SEL, SELH, PT, EN, UB = D + "am_hid_select.c", D + "am_hid_select.h", D + "usb_ptr.c", D + "usb_enum.c", D + "usb_boot.c"
FILES = (SEL, SELH, PT, EN, UB)
HOSTT = ["r0576_sel", "r0576_proj", "r0576_cpro_eq", "r0576_padrep_x", "r0576_recv", "r0576_model_xcheck", "r0576_padglue", "r0576_wire_pad", "r0576_cells_pa", "r0576_reader_fmt",
         "r0576_ptr_r", "r0576_ptt_r", "r0576_wire_p_r", "r0576_kbd_r", "r0576_cells_r"]
TARGETS = "r0576_test_pad_sel r0576_pad_xcheck r0576_test_pad_glue r0576_test_pad_fmt r0576_test_usbp_glue_r r0576_test_ptr_ptt_r r0576_test_ptr_wire_r r0576_test_usbk_glue_r r0576_test_usbk_cells_r"
def k_host():
    rc, o = sh("nice -n 19 cmake --build %s -j3 --target %s > %s/hb.log 2>&1" % (HB, TARGETS, W))
    if rc: return None, ["BUILD"]
    dead = []
    for t in HOSTT:
        rc, o = sh("cd %s && nice -n 19 ctest -R '^%s$' --timeout 900 > %s/ct.log 2>&1" % (HB, t, W))
        if rc: dead.append(t)
    return True, dead
GLOOP = "        if (am_hid_descriptor_walk(P.pj.proj, plen, &scratch)) {"
M = [
 # ---- the selection (am_hid_select.c, pass 1) ----
 ("S01", "layer 1 removed (every top-level application collection selected)", edits((SEL, "if ((app >> 16) == AM_HID_SEL_PAGE_DESKTOP && ((app & 0xFFFFu) == AM_HID_SEL_USAGE_JOY || (app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD)) {", "if (1) {"))),
 ("S02", "layer 1 accepting Mouse 0x02", edits((SEL, "(app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD)) {", "(app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD || (app & 0xFFFFu) == 0x02u)) {"))),
 ("S03", "layer 1 accepting Keyboard 0x06", edits((SEL, "(app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD)) {", "(app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD || (app & 0xFFFFu) == 0x06u)) {"))),
 ("S04", "layer 1 accepting Multi-axis Controller 0x08", edits((SEL, "(app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD)) {", "(app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD || (app & 0xFFFFu) == 0x08u)) {"))),
 ("S05", "the first top-level collection selected instead of the first joystick one", edits((SEL, "                    if (first_top == AM_HID_SEL_NOAPP) {\n                        first_top = app;\n                    }",
    "                    if (first_top == AM_HID_SEL_NOAPP) {\n                        first_top = app;\n                        in_sel = 1u;\n                        info->sel_start = (uint16_t)pos;\n                        info->app = app;\n                        jcount++;\n                    }"))),
 ("S06", "the page bound at the Usage item (C-9)", edits((SEL, "                    fu_page = v >> 16;", "                    fu_page = n == 4u ? v >> 16 : g.page;"), (SEL, "app = (fu_ext ? fu_page : g.page) << 16 | fu_usage;", "app = (fu_ext ? fu_page : fu_page) << 16 | fu_usage;"))),
 ("S07", "PUSHDEEP's bound 4 -> 5", edits((SELH, "#define AM_HID_SEL_PUSH_MAX   4u", "#define AM_HID_SEL_PUSH_MAX   5u"))),
 ("S08", "a long item not refused", edits((SEL, "        if (desc[pos] == 0xFEu || pos + 1u + sel_dlen(desc[pos]) > len) {", "        if (pos + 1u + sel_dlen(desc[pos]) > len) {"))),
 ("S09", "a truncated item not refused (the pass stops early)", edits((SEL, "        if (desc[pos] == 0xFEu || pos + 1u + sel_dlen(desc[pos]) > len) {\n            return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);\n        }",
    "        if (desc[pos] == 0xFEu) {\n            return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);\n        }\n        if (pos + 1u + sel_dlen(desc[pos]) > len) {\n            len = (uint16_t)pos;\n        }"))),
 ("S10", "the 17th usage refused (USAGEQ back)", edits((SEL, "    uint32_t nc = 0u;\n", "    uint32_t nc = 0u, nus = 0u;\n"),
    (SEL, "                if (tag == AM_RI_LOCAL_USAGE && !fu_set) {", "                if (tag == AM_RI_LOCAL_USAGE && ++nus > 16u) {\n                    return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);\n                }\n                if (tag == AM_RI_LOCAL_USAGE && !fu_set) {"),
    (SEL, "            fu_set = 0u;                                                      /* every Main item clears", "            nus = 0u;\n            fu_set = 0u;                                                      /* every Main item clears"))),
 ("S11", "EXTUSAGE at the Input removed", edits((SEL, "if (ext_set && (ext_diff || ext_first != g.page) && cref == AM_HID_SEL_DRIVEN) {", "if (0 && ext_set && (ext_diff || ext_first != g.page) && cref == AM_HID_SEL_DRIVEN) {"))),
 ("S12", "EXTUSAGE widened to a same-page 4-byte Usage", edits((SEL, "if (ext_set && (ext_diff || ext_first != g.page) && cref == AM_HID_SEL_DRIVEN) {", "if (ext_set && (ext_diff || ext_first != g.page || 1) && cref == AM_HID_SEL_DRIVEN) {"))),
 ("S13", "the page of a 4-byte Usage compared at the Usage item (probe A)", edits((SEL, "                    } else if (!ext_set) {\n                        ext_set = 1u;\n                        ext_first = v >> 16;                                  /* C2-1: judged at the Input item that consumes it */\n                    } else if ((v >> 16) != ext_first) {\n                        ext_diff = 1u;\n                    }",
    "                    } else if ((v >> 16) != g.page && cref == AM_HID_SEL_DRIVEN) {\n                        cref = AM_HID_SEL_EXTUSAGE;\n                    }"))),
 ("S14", "a 4-byte Usage Minimum or Maximum not refused", edits((SEL, "                            cref = AM_HID_SEL_EXTUSAGE;                       /* a 4-byte Usage Minimum or Maximum", "                            (void)0;                       /* a 4-byte Usage Minimum or Maximum"))),
 ("S15", "the 1,024 bound off by one (>=)", edits((SEL, "    if (len > AM_HID_SEL_DESC_MAX) {\n        return sel_desc_refuse(info, AM_HID_SEL_LONG);", "    if (len >= AM_HID_SEL_DESC_MAX) {\n        return sel_desc_refuse(info, AM_HID_SEL_LONG);"))),
 ("S16", "the 1,024 bound off by one (> 1,025)", edits((SEL, "    if (len > AM_HID_SEL_DESC_MAX) {\n        return sel_desc_refuse(info, AM_HID_SEL_LONG);", "    if (len > AM_HID_SEL_DESC_MAX + 1u) {\n        return sel_desc_refuse(info, AM_HID_SEL_LONG);"))),
 ("S17", "the 64-byte copy bound off by one (>=)", edits((SEL, "info->cand[k].length > b) {", "info->cand[k].length >= b) {"))),
 ("S18", "the 64-byte copy bound off by one (> b + 1)", edits((SEL, "info->cand[k].length > b) {", "info->cand[k].length > b + 1u) {"))),
 ("S19", "the ID byte left out of the report length", edits((SEL, "    return (r != 0u ? 1u : 0u) + (bits + 7u) / 8u;", "    (void)r;\n    return (bits + 7u) / 8u;"))),
 ("S20", "the MPS ignored (64 used) for every report", edits((SEL, "if (replen[i] != 0u && sel_replen(i, replen[i]) > (uint32_t)mps) {", "if (replen[i] != 0u && sel_replen(i, replen[i]) > 64u) {"))),
 ("S21", "the copy bound read from bits 512 (revision 1's)", edits((SEL, "info->cand[k].length > b) {", "(info->cand[k].length - (info->cand[k].rid != 0u ? 1u : 0u)) * 8u > 512u + 0u * b) {"))),
 ("S22", "FIELDBIG removed", edits((SEL, "(g.size > 255u || g.count > 255u)", "(0)"))),
 ("S23", "the length table summed in uint16 (the cursor kept in 16 bits)", edits((SEL, "uint64_t sum = (uint64_t)replen[r] + (uint64_t)g.size * (uint64_t)g.count;", "uint64_t sum = (uint16_t)(replen[r] + g.size * g.count);"))),
 ("S24", "the table's saturation removed", edits((SEL, "replen[r] = (uint16_t)(sum > AM_HID_SEL_REP_CLAMP ? AM_HID_SEL_REP_CLAMP : sum);", "replen[r] = (uint16_t)sum;"))),
 ("S25", "the table not zeroed at the entry of a call (C3-2)", edits((SEL, "        replen[i] = 0u;\n", "        (void)replen;\n"))),
 ("S26", "foreign reports' lengths ignored (only the selected collection's counted)", edits((SEL, "                replen[r] = (uint16_t)(sum > AM_HID_SEL_REP_CLAMP ? AM_HID_SEL_REP_CLAMP : sum);", "                if (in_sel) replen[r] = (uint16_t)(sum > AM_HID_SEL_REP_CLAMP ? AM_HID_SEL_REP_CLAMP : sum);"))),
 ("S27", "an unselected candidate's length ignored (the last candidate skipped by the MPS rule)", edits((SEL, "if (replen[i] != 0u && sel_replen(i, replen[i]) > (uint32_t)mps) {", "if (replen[i] != 0u && sel_replen(i, replen[i]) > (uint32_t)mps && (nc == 0u || i != crid[nc - 1u])) {"))),
 ("S28", "an ID-less Input counted only inside the selected collection (probe B)", edits((SEL, "                if (r == 0u) {\n                    rid0_input = 1u;", "                if (r == 0u && in_sel) {\n                    rid0_input = 1u;"))),
 ("S29", "Report Size 0 accepted", edits((SEL, "if (g.size == 0u && g.count > 0u && cref == AM_HID_SEL_DRIVEN) {", "if (0) {"))),
 ("S30", "two collections sharing a report accepted", edits((SEL, "if ((r == 0u && outside_noid) || (r != 0u && (outside_ids[r >> 5] & (1u << (r & 31u))) != 0u)) {", "if (0 && ((r == 0u && outside_noid) || (r != 0u && (outside_ids[r >> 5] & (1u << (r & 31u))) != 0u))) {"))),
 ("S31", "TOORID removed (a fifth candidate silently ignored)", edits((SEL, "                            if (cref == AM_HID_SEL_DRIVEN) {\n                                cref = AM_HID_SEL_TOORID;\n                            }", "                            (void)0;"))),
 ("S32", "the Delimiter rule widened to every collection (probe E)", edits((SEL, "            if (tag == AM_RI_MAIN_COLLECTION) {\n                if (depth == 0u && v == 1u) {", "            if (tag == AM_RI_MAIN_COLLECTION) {\n                if (delim_seen) {\n                    return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);\n                }\n                if (depth == 0u && v == 1u) {"))),
 ("S33", "Report ID 0 accepted", edits((SEL, "                if (v == 0u || v > 255u) {", "                if (v > 255u) {"))),
 ("S34", "an unbalanced End Collection accepted", edits((SEL, "    if (depth != 0u || delim) {", "    if (delim) {"))),
 ("S35", "the end-of-pass C2-4 rule removed", edits((SEL, "    if (rid0_input && any_rid) {", "    if (0 && rid0_input && any_rid) {"))),
 ("S36", "MULTIPKT for a long foreign report removed", edits((SEL, "                info->bad_rid = (uint8_t)i;                                   /* C2-2", "                continue;                                   /* C2-2"))),
 # ---- the projection (pass 2) ----
 ("P01", "the Feature rewrite changed to a drop (the cursor moves)", edits((SEL, "                p = 0xB0u | (p & 3u);                                         /* a foreign Input becomes a Feature item", "                *rewrote = 1u;\n                continue;                                         /* a foreign Input becomes a Feature item"))),
 ("P02", "the Feature rewrite removed (the foreign Input kept)", edits((SEL, "                p = 0xB0u | (p & 3u);                                         /* a foreign Input", "                p = p;                                         /* a foreign Input"))),
 ("P03", "the Report ID item kept in the projection", edits((SEL, "                    *rewrote = 1u;                                            /* Report ID items are DROPPED (W4) */\n                }\n                continue;\n", "                    *rewrote = 1u;                                            /* Report ID items are DROPPED (W4) */\n                }\n"))),
 ("P04", "Pop not expanded (no snapshot of the restored shadow)", edits((SEL, "                if (inside) {\n                    sel_snapshot(&w, &g);\n                    wl = g.lmax;\n                    *rewrote = 1u;\n                }", "                (void)inside;"))),
 ("P05", "a snapshot Logical Maximum in the smallest size code (C-4)", edits((SEL, "    sel_put4(w, 0x24u, (uint32_t)g->lmax);", "    sel_put(w, 0x25u);\n    sel_put(w, (uint32_t)g->lmax & 0xFFu);"))),
 ("P06", "the W8 repair removed", edits((SEL, "                        want = (int32_t)uv;", "                        (void)uv;"))),
 ("P07", "the W8 repair applied when the minimum is negative", edits((SEL, "if (g.lmin >= 0 && g.lmax < 0 && (g.lmax_w == 1u || g.lmax_w == 2u)) {", "if (g.lmax < 0 && (g.lmax_w == 1u || g.lmax_w == 2u)) {"))),
 ("P08", "the W8 repair by the FIELD's size (probe D)", edits((SEL, "uint32_t uv = (uint32_t)g.lmax & (g.lmax_w == 1u ? 0xFFu : 0xFFFFu);", "uint32_t uv = (uint32_t)g.lmax & (g.size >= 32u ? 0xFFFFFFFFu : ((1u << g.size) - 1u));"))),
 ("P09", "the W8 repair emitted once only (not after a Pop)", edits((SEL, "                if (want != wl) {", "                if (want != wl && !(*rewrote)) {"))),
 ("P10", "the W8 repair without the fit test (C3-1)", edits((SEL, "if (g.size >= 32u || uv <= (1u << g.size) - 1u) {", "if (1) {"))),
 ("P11", "a Delimiter alternative kept", edits((SEL, "                *rewrote = 1u;                                                /* an alternative: dropped */\n                continue;", "                *rewrote = 1u;                                                /* an alternative: dropped */"))),
 ("P12", "a Delimiter item passed to the walk", edits((SEL, "            kept = 0u;\n            *rewrote = 1u;\n            continue;", "            kept = 0u;\n            *rewrote = 1u;"))),
 ("P13", "a projection over 1,024 bytes walked (truncated)", edits((SEL, "    if (w.over) {\n        return AM_HID_SEL_LONG;\n    }\n    *plen = (uint16_t)w.n;", "    *plen = (uint16_t)(w.over ? w.cap : w.n);"))),
 ("P14", "the snapshot not emitted (the globals in force at the collection lost)", edits((SEL, "            sel_snapshot(&w, &g);                                             /* (1)", "            (void)0;                                             /* (1)"))),
 # ---- the glue (usb_ptr.c under AM_CORES_USB_PAD) ----
 ("G01", "the walk targeting slot 0 instead of the scratch map (the Pico's live-map defect)", edits((PT, GLOOP, "        if (am_hid_descriptor_walk(P.pj.proj, plen, &P.ps[0].map)) {\n            usbh_pad_map_copy(&scratch, &P.ps[0].map);"))),
 ("G02", "the candidates tried in reverse order", edits((PT, "    for (k = 0u; k < info.ncand; k++) {                   /* OP-5.4", "    for (k = info.ncand; k-- > 0u; ) {                   /* OP-5.4"))),
 ("G03", "the Report ID check removed", edits((PT, "    if (P.ps[k].map.report_id != 0u && rep[0] != P.ps[k].map.report_id) {", "    if (0) {"))),
 ("G04", "the Report ID check comparing the wrong byte", edits((PT, "    if (P.ps[k].map.report_id != 0u && rep[0] != P.ps[k].map.report_id) {", "    if (P.ps[k].map.report_id != 0u && rep[n - 1u] != P.ps[k].map.report_id) {"))),
 ("G05", "px_rid not counted", edits((PT, "        P.px[PX_RID]++;", "        (void)0;"))),
 ("G06", "the OR replaced by the last pad's word", edits((PT, "    P.pd_comb = (uint8_t)c;\n    if (c == P.pd_sent) {", "    c = own != PAD_NO_OWN ? own : c;\n    P.pd_comb = (uint8_t)c;\n    if (c == P.pd_sent) {"))),
 ("G07", "the OR replaced by the first slot's word", edits((PT, "            c |= P.ps[i].sw;", "            c = i == 0u ? P.ps[i].sw : c;"))),
 ("G08", "the OR replaced by AND", edits((PT, "            c |= P.ps[i].sw;", "            c = c == 0u ? P.ps[i].sw : (c & P.ps[i].sw);"))),
 ("G09", "the dirty flag not set on no room", edits((PT, "        P.pd_dirty = 1u;\n        P.px[PX_DEFER]++;", "        P.px[PX_DEFER]++;"))),
 ("G10", "the dirty flag not cleared on flush", edits((PT, "        P.pd_dirty = 0u;\n        P.px[PX_FLUSH]++;", "        P.px[PX_FLUSH]++;"))),
 ("G11", "flushed before the room test", edits((PT, "    if (P.pd_dirty && usbh_kbd_free() >= PTR_NEED_PAD) {  /* OP-7.5", "    if (P.pd_dirty) {  /* OP-7.5"))),
 ("G12", "a word sent without room (a SEQ gap)", edits((PT, "    if (usbh_kbd_free() >= PTR_NEED_PAD) {\n        usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)c);", "    if (1) {\n        usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)c);"))),
 ("G13", "0x06 sent for the named device while a generic pad is mounted", edits((PT, "            if (am_hid_mount_count(&P.pmnt) == 0u) {", "            if (1) {"))),
 ("G14", "SW_STATE(0) sent at the last unmount", edits((PT, "            P.pad_sw_last = 0u;\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);       /* no SW_STATE(0)", "            P.pad_sw_last = 0u;\n            usbh_ptr_send(AM_PKT_SW_STATE, 0u);\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);       /* no SW_STATE(0)"))),
 ("G15", "the combined word not recomputed at a non-last unmount", edits((PT, "        usbh_pad_publish(PAD_NO_OWN);                     /* OP-7.6", "        (void)0;                     /* OP-7.6"))),
 ("G16", "DEV_STATUS sent for the second pad's mount", edits((PT, "        P.px[PX_MOUNT]++;                                 /* a later pad: NOTHING is sent", "        usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));\n        (void)usbh_ptr_finish(1u);\n        P.px[PX_MOUNT]++;                                 /* a later pad: NOTHING is sent"))),
 ("G17", "DEV_STATUS 0x06 sent for a refused interface", edits((PT, "        res->rid = v == AM_HID_SEL_MULTIPKT ? info.bad_rid : 0u;\n        res->verdict = v;", "        res->rid = v == AM_HID_SEL_MULTIPKT ? info.bad_rid : 0u;\n        usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | PTR_DEV_UNSUPPORTED));\n        (void)usbh_ptr_finish(1u);\n        res->verdict = v;"))),
 ("G18", "a ninth pad given a slot (slot 1 shared at POOLFULL)", edits((PT, "            sl = usbh_pad_slot_alloc();\n            if (sl == 0u) {\n                res->verdict = AM_HID_SEL_POOLFULL;", "            sl = usbh_pad_slot_alloc();\n            if (sl == 0u) {\n                sl = 1u;\n            }\n            if (sl == 0u) {\n                res->verdict = AM_HID_SEL_POOLFULL;"))),
 ("G19", "the slot not freed at unmount", edits((PT, "    if (p->pk == 2u && am_hid_mount_has(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {\n        usbh_pad_slot_free(p);\n        P.px[PX_UNMOUNT]++;", "    if (p->pk == 2u && am_hid_mount_has(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {\n        p->pm = 0u;\n        P.px[PX_UNMOUNT]++;"))),
 ("G20", "the named device not given a slot (decoded from slot 0 whatever it holds)", edits((PT, "        usbh_pad_map_copy(&P.ps[sl - 1u].map, &P.map);\n        p->pm = (uint8_t)sl;", "        p->pm = (uint8_t)sl;"))),
 ("G21", "a refused named device armed (the arm refusal dropped)", edits((PT, "    if (p->pk == 2u && P.pt[PD_MAP] == 2u && p->pm == 0u) {\n        return 0;", "    if (0) {\n        return 0;"), (EN, "    if (p->pk == 2u && S.ptr.pt[PD_MAP] == 2u && p->pm == 0u) {\n        return;", "    if (0) {\n        return;"))),
 ("G22", "a generic pad refused the arm while the named template is refused (R0574's condition kept at both arm refusals)", edits((PT, "    if (p->pk == 2u && P.pt[PD_MAP] == 2u && p->pm == 0u) {\n        return 0;", "    if (p->pk == 2u && P.pt[PD_MAP] == 2u) {\n        return 0;"),
    (EN, "    if (p->pk == 2u && S.ptr.pt[PD_MAP] == 2u && p->pm == 0u) {\n        return;", "    if (p->pk == 2u && S.ptr.pt[PD_MAP] == 2u) {\n        return;"))),
 ("G23", "DEAD does not free the slots", edits((PT, "            S.s[w].p[k].pm = 0u;                          /* OP-6.4: DEAD frees every slot", "            (void)0;                          /* OP-6.4: DEAD frees every slot"),
    (PT, "    for (k = 0u; k < AM_HID_MOUNT_SLOTS; k++) {\n        P.ps[k].used = 0u;\n        P.ps[k].sw = 0u;\n    }\n    P.pd_comb = 0u;", "    P.pd_comb = 0u;"))),
 ("G24", "a pad report discarded for room (R0574's MJ-8.5 (b) back)", edits((PT, "        usbh_pad_report(p, rep, n);                       /* OP-7.3, OP-7.5", "        if (usbh_kbd_free() < PTR_NEED_PAD) {\n            P.pt[PD_LOST]++;\n            return;\n        }\n        usbh_pad_report(p, rep, n);                       /* OP-7.3, OP-7.5"))),
 ("G25", "the descriptor over 1,024 bytes copied anyway (the glue's LONG removed)", edits((PT, "    if (len > AM_HID_SEL_DESC_MAX) {\n        return AM_HID_SEL_LONG;                           /* (1)", "    if (len > 65535u) {\n        return AM_HID_SEL_LONG;                           /* (1)"))),
 # ---- usb_enum.c under AM_CORES_USB_PAD: the call, the record, the counters, classify, removal ----
 ("E01", "a never-mounted pipe's slot leaked at removal", edits((EN, "            if (d->p[pp].pk == 0u && d->p[pp].pm != 0u) {\n                usbh_ptr_unmount(ws, pp);", "            if (0) {\n                usbh_ptr_unmount(ws, pp);"))),
 ("E02", "a DRIVEN interface not classified pk 2", edits((EN, "        } else if (p->pm != 0u && S.ptr.enabled) {\n            p->pk = 2u;", "        } else if (0) {\n            p->pk = 2u;"))),
 ("E03", "the selection called before the dump (E15's order)", edits((EN, "            usbh_rdesc_dump(ws, d->p[C.ifi].ifn, len);       /* MJ-9.1: after the HID LEN record, for every other class 3/0/0 interface whose request completed */\n#ifdef AM_CORES_USB_PAD\n            usbh_padcls(ws, C.ifi, len);",
    "#ifdef AM_CORES_USB_PAD\n            usbh_padcls(ws, C.ifi, len);\n#endif\n            usbh_rdesc_dump(ws, d->p[C.ifi].ifn, len);       /* MJ-9.1: after the HID LEN record, for every other class 3/0/0 interface whose request completed */\n#ifdef AM_CORES_USB_PAD"))),
 ("E04", "px_walk counting a skipped interface", edits((EN, "            usbh_log(USBH_REC_HID, ws, p->ifn, USBH_HID_SKIP, 0u, 0u, 0u, 0u);\n            C.ifi++;\n            continue;", "            usbh_log(USBH_REC_HID, ws, p->ifn, USBH_HID_SKIP, 0u, 0u, 0u, 0u);\n            S.ptr.px[PX_WALK]++;\n            C.ifi++;\n            continue;"))),
 ("E05", "the PADCLS record written twice (two owners)", edits((EN, "    S.ptr.px[PX_PRJ] += res.prj;\n", "    S.ptr.px[PX_PRJ] += res.prj;\n    usbh_log(USBH_REC_PADCLS, ws, (uint32_t)S.s[ws].p[ifi].ifn << 8 | v, res.app, 0u, 0u, 0u, 0u);\n"))),
 ("E06", "the PADCLS verdict code swapped (notjoy recorded as struct)", edits((EN, "(uint32_t)S.s[ws].p[ifi].ifn << 8 | v, res.app,", "(uint32_t)S.s[ws].p[ifi].ifn << 8 | (v == 1u ? 2u : v), res.app,"))),
 ("E07", "a counter on the wrong verdict (notjoy counted as struct)", edits((EN, "        S.ptr.px[PX_NOTJOY]++;", "        S.ptr.px[PX_STRUCT]++;"))),
 ("E08", "px_coll counting the collections instead of the extra ones", edits((EN, "    S.ptr.px[PX_COLL] += extra;", "    S.ptr.px[PX_COLL] += res.ncoll;"))),
 ("E09", "the record's extra field taken as ncoll", edits((EN, "res.rid | res.ncand << 8 | extra << 16,", "res.rid | res.ncand << 8 | res.ncoll << 16,"))),
 ("E10", "the dt measured around the wrong call (both reads after the call)", edits((EN, "    uint64_t t0 = usbh_hw_now(), dt;\n    uint32_t v = usbh_ptr_pad_walk(ws, ifi, len, &res), extra = res.ncoll > 1u ? res.ncoll - 1u : 0u;\n", "    uint64_t t0, dt;\n    uint32_t v = usbh_ptr_pad_walk(ws, ifi, len, &res), extra = res.ncoll > 1u ? res.ncoll - 1u : 0u;\n    t0 = usbh_hw_now();\n"))),
 # ---- the printer (usb_boot.c) ----
 ("F01", "the PADCLS app printed with a 0x prefix", edits((UB, "            fb_hexnz(&b, r->b >> 16);\n            fb_c(&b, ':');", "            fb_s(&b, \"0x\");\n            fb_hexnz(&b, r->b >> 16);\n            fb_c(&b, ':');"))),
 ("F02", "the status token's walk and drv swapped", edits((UB, "        ln_d(\"walk\", x[PX_WALK]);\n        ln_d(\"drv\", x[PX_DRV]);", "        ln_d(\"walk\", x[PX_DRV]);\n        ln_d(\"drv\", x[PX_WALK]);"))),
 ("F03", "the PADCLS projection length printed as the source length", edits((UB, "        fb_c(&b, '/');\n        fb_dec(&b, r->d >> 16);\n        fb_kd(&b, \"mps\", r->f >> 16);", "        fb_c(&b, '/');\n        fb_dec(&b, r->d & 0xFFFFu);\n        fb_kd(&b, \"mps\", r->f >> 16);"))),
]
def run_mutant(label, edit):
    saved = {p: rd(p) for p in FILES}
    err = edit()
    if err:
        for p, t in saved.items(): wr(p, t)
        return ("VAC", err)
    if PLANT:
        res = ("PLANTED", "")
    else:
        ok, d = k_host()
        if ok is None: res = ("VAC", "the host build fails (a mutant that does not compile kills nothing)")
        elif d: res = ("KILLED", d)
        else: res = ("SURVIVED", "")
    for p, t in saved.items(): wr(p, t)
    return res
def baseline():
    if PLANT: return True
    rc, o = sh("nice -n 19 cmake -S %s -B %s > %s/cfg.log 2>&1" % (T, HB, W))
    if rc: print("[FAIL] the host configure fails"); return False
    ok, d = k_host()
    print("  baseline host   %s" % ("PASS" if ok and not d else "FAIL " + " ".join(d)))
    return bool(ok) and not d
if not baseline():
    print("[FAIL] the unmutated scratch tree does not pass: no mutant is run"); sys.exit(2)
n = 0; killed = 0; surv = []; vac = []
for label, what, edit in M:
    if ONLY and label not in ONLY: continue
    n += 1
    st, info = run_mutant(label, edit)
    if st == "VAC": vac.append(label); print("  %-5s VACUOUS  %s: %s" % (label, what, info))
    elif st == "PLANTED": print("  %-5s planted  %s" % (label, what))
    elif st == "KILLED": killed += 1; print("  %-5s KILLED by %s   [%s]" % (label, info[0], what)); print("        all killers: %s" % ", ".join(info))
    else: surv.append(label); print("  %-5s SURVIVED  [%s]" % (label, what))
    sys.stdout.flush()
print("mutants run: %d; killed: %d/%d; survivors: %s; vacuous: %s" % (n, killed, n, surv or "none", vac or "none"))
sys.exit(3 if vac else (1 if surv else 0))
PY
