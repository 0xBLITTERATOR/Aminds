#!/usr/bin/env bash
#
# mutate_r0572.sh - R0572's mutants M1-M39 (specs/external_drives_menu.txt 14.10): each is a one-place edit of a scratch copy of the tree (outside every repository), the
# named tests are built and run on it, and the mutant must make at least one of them FAIL (a mutant whose edit does not apply exactly once is VACUOUS, which fails the run).
# The M33 (the colour rule moved into fb_on_line -> T-ID) needs two board images and is run by tools of its own (docs/gate3, tid_*.txt), not here.
# Usage: bash mutate_r0572.sh <repo-root> [M-label ...]        (a subset by label; default all)          exit 0 iff every mutant is killed
set -u
export LC_ALL=C
SRC="$(cd "${1:?usage: mutate_r0572.sh <repo-root> [label ...]}" && pwd)"; shift
ONLY="$*"
W="${R0572_MUT_DIR:-/home/francesco/aminds-build/r0572-mut}"
case "${W}" in "${SRC}"/*) echo "[FAIL] the scratch directory is inside the tree"; exit 2;; esac
mkdir -p "${W}"; export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
TREE="${W}/tree"; B="${W}/build"
if [ ! -d "${TREE}" ] || [ "${R0572_MUT_FRESH:-1}" = 1 ]; then
    [ -e "${TREE}" ] && rm -r "${TREE}"
    mkdir -p "${TREE}"
    (cd "${SRC}" && git archive HEAD | tar -x -C "${TREE}") || exit 2   # the committed tree: the working tree must be clean
    [ -z "$(cd "${SRC}" && git status --porcelain -- src include tools tests releases CMakeLists.txt)" ] || { echo "[FAIL] the working tree is not clean: commit first"; exit 2; }
fi
echo "=== mutate_r0572.sh: the scratch tree ${TREE} ($(cd "${SRC}" && git rev-parse --short HEAD) + the working tree), build ${B} ==="
export R0572_TREE="${TREE}" R0572_BUILD="${B}" R0572_ONLY="${ONLY}"
python3 -I -B - <<'PY'
import os, subprocess, sys, shutil
T = os.environ["R0572_TREE"]; B = os.environ["R0572_BUILD"]; ONLY = os.environ.get("R0572_ONLY", "").split()
env = dict(os.environ)
HOST = "releases/R0572_External_Drives_Menu/tests/host"
def sh(cmd, timeout=3000):
    r = subprocess.run(cmd, shell=True, capture_output=True, text=True, env=env, timeout=timeout)
    return r.returncode, (r.stdout + r.stderr)
def rd(p): return open(os.path.join(T, p), encoding="utf-8", errors="surrogateescape").read()
def wr(p, t): open(os.path.join(T, p), "w", encoding="utf-8", errors="surrogateescape").write(t)
def once(p, old, new):
    t = rd(p)
    if t.count(old) != 1: return "VACUOUS (%d matches of %r in %s)" % (t.count(old), old[:50], p)
    wr(p, t.replace(old, new)); return None

MENU = "src/hal/rpi4/am_disk_menu.c"; MENUH = "src/hal/rpi4/am_disk_menu.h"; MAIN = "src/hal/rpi4/main.c"; FB = "src/hal/rpi4/am_fb_rpi4.c"
CML = "src/hal/rpi4/CMakeLists.txt"; MACH = "src/machine/am_machine.c"
ORANGE = "(code == 0x05u || code == 0x06u) ? AM_FB_PANEL_BAR : AM_FB_PANEL_FG"
DEFAULT_TERMS = ["AMINDS_KICKSTART_ROM", 'AMINDS_LAYOUT STREQUAL "default"', "NOT AMINDS_FLIP_CAL", "NOT AMINDS_SMP_BARRIER", "NOT AMINDS_SMP_FAULT_TEST", "NOT AMINDS_SUBSTRATE_PROBE",
                 "NOT AMINDS_ENGINE_PROFILE", "NOT AMINDS_VSYNC_ALIGN", "NOT AMINDS_CORES_K", "NOT AMINDS_CORES_FORCE_WAIT", "NOT AMINDS_NO_MUSIC", "NOT AMINDS_BRINGUP_STAGES",
                 "NOT AMINDS_VSYNC_PROBE", "NOT AMINDS_USB_HOST"]

def drop_term(term):
    def f():
        t = rd(CML)
        a = t.index("set(_aminds_xd_default OFF)\nif("); b = t.index("set(_aminds_xd_default ON)")
        blk = t[a:b]
        for form in ("\n   AND " + term, " AND " + term, "\n   AND " + term + "\n", term + " AND "):
            if blk.count(form) >= 1 and term in blk:
                blk2 = blk.replace(form, "", 1) if form != term + " AND " else blk.replace(form, "", 1)
                if blk2 != blk:
                    wr(CML, t[:a] + blk2 + t[b:]); return None
        return "VACUOUS (term %s not found in the block)" % term
    return f
def add_board_hash():
    return once(CML, "AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_USB_HOST)\n    set(_aminds_xd_default ON)", "AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_USB_HOST AND NOT AMINDS_BOARD_HASH)\n    set(_aminds_xd_default ON)")
def move_decl_below():
    t = rd(CML)
    i = t.index('option(AMINDS_EXT_DRIVES "R0570 (ADR-0091 D3.4), default computed'); e = t.index("\n", i) + 1
    line = t[i:e]; t = t[:i] + t[e:]
    j = t.index("if(AMINDS_EXT_DRIVES)\n    add_compile_definitions(AM_EXT_DRIVES=1)")
    wr(CML, t[:j] + line + t[j:]); return None
def m24():
    return once(MAIN, "    /* 1. the poll */\n    g_dm_fields++;", "    /* 1. the poll */\n    g_dm_fields++;\n    { am_dm_view_t vv; ks_dm_fill_units(m, &vv); }   /* MUTANT: the light read with the menu closed */")
def m17():
    r = once(MAIN, "        if (!ks_dm_busy()) {\n            o = ks_dm_ident_check(hv->req_unit, idx);", "        if (0) {\n            o = ks_dm_ident_check(hv->req_unit, idx);")
    if r: return r
    return once(MAIN, "            o = ks_disk_swap(m, hv->req_unit, s->name[idx]);\n", "            o = ks_disk_swap(m, hv->req_unit, s->name[idx]);\n            if (o == AM_DM_OUT_ARMED && ks_dm_ident_check(hv->req_unit, idx) != AM_DM_OUT_NONE) { o = AM_DM_OUT_REFUSED_IDENT; }   /* MUTANT: after the eject */\n")

# label: (edit callable, killers)
M = [
 ("M1",  lambda: once(MENUH, "#define AM_DM_KEY_F1      0x50u\n#define AM_DM_KEY_F2      0x51u\n#define AM_DM_KEY_F3      0x52u\n#define AM_DM_KEY_F4      0x53u", "#define AM_DM_KEY_F1      0x4Fu\n#define AM_DM_KEY_F2      0x50u\n#define AM_DM_KEY_F3      0x51u\n#define AM_DM_KEY_F4      0x52u"), ["menu"]),
 ("M2",  lambda: once(MENU, "        if (code == AM_DM_KEY_ESC) {\n            dm_close(m, port);\n        }\n        return;", "        if (code == AM_DM_KEY_ESC) {\n            dm_close(m, port);\n        }\n#ifdef AM_EXT_DRIVES\n        if (code >= AM_DM_KEY_F1 && code <= AM_DM_KEY_F4) { m->tab = (uint8_t)(code - AM_DM_KEY_F1); }\n#endif\n        return;"), ["menu"]),
 ("M3",  lambda: once(MENU, "        if (m->state == AM_DM_OPEN) {\n            dm_key(m, port, code);", "        if (m->state == AM_DM_OPEN || (m->state == AM_DM_INSERTING && code >= AM_DM_KEY_F1 && code <= AM_DM_KEY_F4)) {\n            dm_key(m, port, code);"), ["menu"]),
 ("M4",  lambda: once(MENU, "    m->tab = 0u;   /* R0572 (A3.2; his D3 a", "    /* MUTANT: the open keeps the last tab */ (void)0;   /* R0572 (A3.2; his D3 a"), ["menu"]),
 ("M5",  lambda: once(MENU, "m->view.u[m->tab].conn == 0u && code != AM_DM_KEY_ESC) {", "m->view.u[m->tab].conn == 0u && code != AM_DM_KEY_ESC && code != AM_DM_KEY_RETURN) {"), ["menu"]),
 ("M6",  lambda: once(MENU, "((uint32_t)m->tab << 14) | (uint32_t)(m->cursor + 1u);   /* one store (A3.6) */", "((uint32_t)m->tab << 13) | (uint32_t)(m->cursor + 1u);   /* one store (A3.6) */"), ["menu", "take"]),
 ("M7",  lambda: once(MENU, "            m->status = AM_DM_ST_NONE;\n        }\n        return;\n    }\n    if (m->tab != 0u", "        }\n        return;\n    }\n    if (m->tab != 0u"), ["menu"]),
 ("M8",  lambda: once(MENU, "span->c1 = (uint8_t)(11u * tab + 11u);", "span->c1 = (uint8_t)(11u * tab + 10u);"), ["menu", "panel"]),
 ("M9",  lambda: once(MENU, "out[base + 9u] = (char)(0x02u + 2u * f);", "out[base + 10u] = (char)(0x02u + 2u * f);"), ["menu"]),
 ("M10a", lambda: once(MENU, "dm_unit_held(v, j) == (int)idx", "dm_unit_held(v, j) <= (int)idx"), ["menu"]),
 ("M10b", lambda: once(MENU, "if (j != tab && dm_unit_conn(v, j) && dm_unit_held(v, j) == (int)idx) {", "if (dm_unit_conn(v, j) && dm_unit_held(v, j) == (int)idx) {"), ["menu"]),
 ("M11", lambda: once(MENU, "    return (v->u[u & 3u].conn != 0u && v->u[u & 3u].drive == AM_DM_DRIVE_CATALOGUED) ? (int)v->u[u & 3u].idx : -1;", "    return (v->u[u & 3u].conn != 0u && v->u[u & 3u].drive == AM_DM_DRIVE_CATALOGUED && v->pend_unit != (u & 3u)) ? (int)v->u[u & 3u].idx : -1;"), ["menu"]),
 ("M12", lambda: once(MENU, "    (void)dm_put(out, at, post, AM_DM_COLS);\n}", "    if (lp + ln + lq <= AM_DM_COLS) { (void)dm_put(out, at, post, AM_DM_COLS); }\n}"), ["menu"]),
 ("M13", lambda: once(MENU, "st != AM_DM_ST_INSERTING && ru != tab) {", "st != AM_DM_ST_INSERTING && 0) {"), ["menu"]),
 ("M14", lambda: once(MENU, "out[at++] = ((unsigned char)s[i] < 0x20u) ? (char)AM_DM_CELL_CUT : s[i];", "out[at++] = s[i];"), ["panel", "menu"]),
 ("M15", lambda: once(MENU, "                if (f > AM_DM_LIGHT_WRITE) {", "                f = (f == 1u) ? 2u : ((f == 2u) ? 1u : f);\n                if (f > AM_DM_LIGHT_WRITE) {"), ["menu", "panel"]),
 ("M16", lambda: once(MAIN, "    int other = ks_dm_holder(unit, idx);\n    int rc = AM_STORAGE_OK;", "    int other = -1;\n    int rc = AM_STORAGE_OK;"), ["take"]),
 ("M17", m17, ["take"]),
 ("M18", lambda: once(MAIN, "            o = ks_disk_swap(m, hv->req_unit, s->name[idx]);\n", "            (void)am_disk_select_set_current(s, s->name[idx]);   /* MUTANT: a DF1 request writes current */\n            o = ks_disk_swap(m, hv->req_unit, s->name[idx]);\n"), ["take", "obs"]),
 ("M19a", lambda: once(MAIN, "    g_dm_aux = (uint8_t)other;\n    return AM_DM_OUT_REFUSED_INDRIVE;", "    g_dm_aux = (uint8_t)(other + 1);\n    return AM_DM_OUT_REFUSED_INDRIVE;"), ["take"]),
 ("M19b", lambda: once(MENU, 'dm_df(b, aux, "");', 'dm_df(b, aux + 1u, "");'), ["menu"]),
 ("M20", lambda: once(MAIN, "return g_xd_drive[hv->req_unit] == (uint8_t)AM_DM_DRIVE_CATALOGUED && !busy && hv->req_index_plus1 != 0u", "return g_xd_drive[hv->req_unit] == (uint8_t)AM_DM_DRIVE_CATALOGUED && hv->req_index_plus1 != 0u"), ["take"]),
 ("M21", lambda: once(MENUH, "#define AM_DM_LIGHT_WINDOW_CCK 568408ull", "#define AM_DM_LIGHT_WINDOW_CCK 568409ull"), ["light"]),
 ("M22", lambda: once(MENU, "((fields >> 2) & 1u) != 0u", "((fields >> 3) & 1u) != 0u"), ["light", "take"]),
 ("M23", lambda: once(MENU, "    if (motor == 0u) {\n        return AM_DM_LIGHT_OFF;\n    }\n", ""), ["light"]),
 ("M24", m24, ["take", "obs"]),
 ("M25", lambda: once(MACH, "    status = am_drive_light(d, &out->motor, &out->last_write_cck);", "    ((am_drive_t *)d)->last_write_cck++;   /* MUTANT: the entry writes a drive member */\n    status = am_drive_light(d, &out->motor, &out->last_write_cck);"), ["light"]),
 ("M26", lambda: once(CML, "if(AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL \"default\" AND NOT AMINDS_FLIP_CAL\n   AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE\n   AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT AND NOT AMINDS_NO_MUSIC\n   AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_USB_HOST)", "if(AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL \"default\"\n   AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE\n   AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT AND NOT AMINDS_NO_MUSIC\n   AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_USB_HOST)"), ["default"]),
 ("M27", move_decl_below, ["default"]),
 ("M28", lambda: once(FB, ORANGE, "(code >= 0x03u && code <= 0x06u) ? AM_FB_PANEL_BAR : AM_FB_PANEL_FG"), ["panel"]),
 ("M29", lambda: once(FB, "if (attr == AM_FB_PANEL_ATTR_BAR || (c >= c0 && c < c1)) {", "if ((attr == AM_FB_PANEL_ATTR_BAR || (c >= c0 && c < c1)) && !(code == 0x05u || code == 0x06u)) {"), ["panel"]),
 ("M30", lambda: once(FB, ORANGE, "(code == 0x05u) ? AM_FB_PANEL_BAR : AM_FB_PANEL_FG"), ["panel"]),
 ("M31a", lambda: once(FB, ORANGE, "(code < 0x20u) ? AM_FB_PANEL_BAR : AM_FB_PANEL_FG"), ["panel"]),
 ("M31b", lambda: once(FB, "if (attr == AM_FB_PANEL_ATTR_BAR || (c >= c0 && c < c1)) {\n                ink[c] = AM_FB_PANEL_BG;                                           /* the bar's colours: index 0 on 3 */\n                paper[c] = AM_FB_PANEL_BAR;\n            } else {", "if ((c >= c0 && c < c1)) {\n                ink[c] = AM_FB_PANEL_BG;                                           /* the bar's colours: index 0 on 3 */\n                paper[c] = AM_FB_PANEL_BAR;\n            } else if (attr == AM_FB_PANEL_ATTR_BAR) {\n                ink[c] = AM_FB_PANEL_BAR; paper[c] = AM_FB_PANEL_BAR;\n            } else {"), ["panel"]),
 ("M32", lambda: once(FB, ORANGE, "(code == 0x05u || code == 0x06u) ? AM_FB_PANEL_RULE : AM_FB_PANEL_FG"), ["panel"]),
 ("M34", lambda: once(FB, "    diff = (p->attr[text_row] != (uint8_t)attr) || (p->span[text_row][0] != (uint8_t)c0) || (p->span[text_row][1] != (uint8_t)c1);", "    diff = (p->attr[text_row] != (uint8_t)attr);"), ["panel"]),
 ("M35", lambda: once(MENU, "(now_cck >= last_write_cck) && ((now_cck - last_write_cck) <= AM_DM_LIGHT_WINDOW_CCK)", "((now_cck > last_write_cck ? now_cck - last_write_cck : last_write_cck - now_cck) <= AM_DM_LIGHT_WINDOW_CCK)"), ["light"]),
 ("M36-USB_HOST", drop_term("NOT AMINDS_USB_HOST"), ["default"]),
 ("M36-VSYNC_PROBE", drop_term("NOT AMINDS_VSYNC_PROBE"), ["default"]),
 ("M36-CORES_K", drop_term("NOT AMINDS_CORES_K"), ["default"]),
 ("M36-NO_MUSIC", drop_term("NOT AMINDS_NO_MUSIC"), ["default"]),
 ("M36-LAYOUT", drop_term('AMINDS_LAYOUT STREQUAL "default"'), ["default"]),
 ("M36-BOARD_HASH", add_board_hash, ["default"]),
 ("M37", lambda: once(FB, "if (attr == AM_FB_PANEL_ATTR_BAR || (c >= c0 && c < c1)) {", "if (attr == AM_FB_PANEL_ATTR_BAR) {"), ["panel"]),
 ("M38a", lambda: once(MAIN, '    uart0_puts("[R0572] df");\n    put_dec((uint64_t)unit);\n    uart0_puts(" disk change NOT taken: ");', '    uart0_puts("[R0572] ");\n    uart0_puts(" disk change NOT taken: ");'), ["take"]),
 ("M38b", lambda: once(MAIN, '    uart0_puts("[R0572] df");\n    put_dec((uint64_t)unit);\n    uart0_puts(" disk change NOT taken: ");\n    uart0_puts(want);', '    uart0_puts(want);'), ["take"]),
 ("M40", lambda: once(MAIN, "    if (hv->req_unit != 0u) {                                   /* R0572 (spec 5.1 (2)): the line names the drive after its tag */", "    if (0) {"), ["take-hash"]),
 ("M39", lambda: once(MENU, "((unsigned char)s[i] < 0x20u) ? (char)AM_DM_CELL_CUT : s[i];", "((unsigned char)s[i] < 0x20u && (unsigned char)s[i] > 6u) ? (char)AM_DM_CELL_CUT : s[i];"), ["panel", "menu"]),
]

def kill(k):
    if k == "menu":    return sh("cd %s && nice -n 19 cmake --build . -j3 --target test_xd_menu > build.log 2>&1 && ./test_xd_menu" % B)
    if k == "take":    return sh("cd %s && nice -n 19 cmake --build . -j3 --target test_xd_take > build.log 2>&1 && ./test_xd_take" % B)
    if k == "take-hash": return sh("cd %s && nice -n 19 cmake --build . -j3 --target test_xd_take_hash > build.log 2>&1 && ./test_xd_take_hash" % B)
    if k == "light":   return sh("cd %s && nice -n 19 cmake --build . -j3 --target test_xd_light > build.log 2>&1 && ./test_xd_light" % B)
    if k == "panel":   return sh("cd %s && bash %s/%s/run_xd_panel_tests.sh" % (B, T, HOST))
    if k == "default": return sh("bash %s/%s/check_ext_drives_default.sh" % (T, HOST))
    if k == "obs":     return sh("cd %s && bash tests/check_component_observation.sh" % T)
    raise SystemExit("unknown killer " + k)

os.makedirs(B, exist_ok=True)
rc, out = sh("cd %s && nice -n 19 cmake -S %s -B . > cfg.log 2>&1" % (B, T)); 
if rc: print("[FAIL] cmake configure of the scratch tree failed"); sys.exit(2)
# the unmutated tree must pass every killer first
base_ok = True
for k in ("menu", "light", "take", "take-hash", "panel", "default", "obs"):
    rc, out = kill(k)
    print("  baseline %-8s %s" % (k, "PASS" if rc == 0 else "FAIL"))
    if rc: base_ok = False; print(out[-600:])
if not base_ok: print("[FAIL] the unmutated scratch tree does not pass: no mutant is run"); sys.exit(2)
survivors = []; vac = []; n = 0
for label, edit, killers in M:
    if ONLY and label not in ONLY and label.split("-")[0] not in ONLY: continue
    n += 1
    saved = {}
    for p in (MENU, MENUH, MAIN, FB, CML, MACH):
        saved[p] = rd(p)
    r = edit()
    if r:
        print("  %-16s %s" % (label, r)); vac.append(label)
    else:
        killed_by = []
        for k in killers:
            rc, out = kill(k)
            if rc != 0: killed_by.append(k)
        if killed_by: print("  %-16s KILLED by %s" % (label, ", ".join(killed_by)))
        else: print("  %-16s SURVIVED (%s all passed)" % (label, ", ".join(killers))); survivors.append(label)
    for p, t in saved.items(): wr(p, t)
print("mutants run: %d; survivors: %s; vacuous: %s" % (n, survivors or "none", vac or "none"))
sys.exit(1 if (survivors or vac) else 0)
PY
