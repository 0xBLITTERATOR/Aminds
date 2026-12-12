#!/usr/bin/env bash
#
# mutate_r0571.sh - R0571's mutants (specs/external_drives_board.txt 13.11; ADR-0092 D11: "each amended where it lives, with its reason and a
# mutant"). Each mutant is one edit of a scratch copy of <commit> (git archive, outside every repository), and the test it names must FAIL on
# it. A mutant whose build fails is NOT a kill: it is reported "BUILD FAILED - not a kill" and the run fails. The scratch tree's host build is
# configured once and rebuilt per mutant (only the targets the test needs); every file is restored after its mutant.
#   X1-X31 spec 13.11 (X27b is C-3 b's and does not apply: his C-3 a); C1-C6 the amended checks' own mutants (D11).
# Tests that read the ROM or the ADFs in place (X18 T-HASH, X19 T-RX, X31 T-LIFE) run here too; nothing of their content is printed.
# Usage: bash mutate_r0571.sh <commit> <out-dir> [ID ...]        exit 0 iff every mutant run is killed
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="$(git -C "${REPO}" rev-parse --verify "${1:?usage: mutate_r0571.sh <commit> <out-dir> [ID ...]}^{commit}")" || exit 2
mkdir -p "${2:?usage}"; OUT="$(cd "$2" && pwd)"; shift 2
W="${TMPDIR:-/tmp}/r0571-mut"; T="${W}/t"; HB="${W}/host"
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree"; exit 2; }; d="$(dirname "${d}")"; done
[ -e "${W}" ] && rm -r "${W}"
mkdir -p "${T}"; git -C "${REPO}" archive "${C}" | tar -x -C "${T}"
export PATH="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}:${PATH}"
echo "=== mutate_r0571.sh at ${C:0:12} ==="
cmake -B "${HB}" -S "${T}" > "${OUT}/mut_cfg.log" 2>&1 || { echo "[FAIL] the scratch host build does not configure"; exit 2; }
nice -n 19 cmake --build "${HB}" -j"${R0571_J:-3}" --target test_xd_config test_xd_storage test_xd_driver refexport_xd refexport_new oracle test_xd_hash r0571_xd_life \
    > "${OUT}/mut_build0.log" 2>&1 || { echo "[FAIL] the scratch host build does not build unmutated"; exit 2; }
XDELF="${R0571_XD_ELF:-}"
export XDOFF_GIT="${REPO}"
exec python3 -I -B - "${T}" "${HB}" "${OUT}" "${XDELF}" "$@" <<'PY'
import os, re, subprocess, sys, shutil
T, HB, OUT, XDELF = sys.argv[1:5]; ONLY = set(sys.argv[5:])
ROM = "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom"; FL = "/home/francesco/Amiga_Floppy"
M = "src/hal/rpi4/main.c"; S = "src/hal/rpi4/am_storage_rpi4.c"; X = "src/hal/am_xd_config.c"
def sh(cmd, log):
    with open(log, "w") as f:
        return subprocess.run(cmd, shell=True, cwd=T, stdout=f, stderr=subprocess.STDOUT).returncode
def build(targets, log): return sh("nice -n 19 cmake --build '%s' -j3 --target %s" % (HB, " ".join(targets)), log)
# test kinds: (targets to build, command whose non-zero exit is the kill)
K = {
 "T-CFG":  (["test_xd_config"], "'%s/test_xd_config'" % HB),
 "T-STOR": (["test_xd_storage"], "'%s/test_xd_storage'" % HB),
 "T-PON":  (["test_xd_driver"], "'%s/test_xd_driver'" % HB),
 "T-BOOT": ([], "AMINDS_CHECK_ROOT='%s' bash releases/R0571_External_Drives_Board/tests/host/check_xd_boot.sh" % T),
 "T-HASH": (["test_xd_hash"], "'%s/test_xd_hash' %s %s/Wb13_1.adf '%s/Eon (The Black Lotus) B.adf' '%s/State of the Art (Spaceballs).adf'" % (HB, ROM, FL, FL, FL)),
 "T-RX":   (["refexport_xd", "refexport_new", "oracle"], "bash releases/R0571_External_Drives_Board/tests/host/rx_r0571.sh '%s' '%s/rx' 300" % (HB, OUT)),
 "T-LIFE": (["r0571_xd_life"], "'%s/r0571_xd_life' life %s 200" % (HB, ROM)),
 "HASH10": ([], "bash tests/check_board_hash.sh"),
 "BOOTIMG":([], "bash tools/check_rpi4_boot_image.sh '%s' '%s'" % (XDELF, XDELF.replace("aminds_rpi4_boot.elf", "kernel8.img"))),
 "SPELL":  ([], "bash tools/check_r0463_line_spelling.sh"),
 "FATFS":  ([], "bash tests/check_fatfs_call_sites.sh"),
 "MBOX":   ([], "bash tests/check_flip_mbox.sh"),
 "CCO":    ([], "bash tests/check_component_observation.sh"),
 "CD4":    ([], "CD_RULES=CD4 bash tests/check_cores_default.sh"),
 "OFFV":   ([], "python3 -I releases/R0571_External_Drives_Board/tests/host/xd_off_view.py --check f7e2a83e src/hal/rpi4/main.c"),
}
MUT = [
 ("X1", X, "if (*a > (uint8_t)'3') {", "if (*a > (uint8_t)'4') {", "T-CFG", "the parser accepts external 4"),
 ("X2", X, "        return xd_refuse(out, AM_XD_R_KEY, line);\n    }\n    if (!have_ext) {", "        continue;\n    }\n    if (!have_ext) {", "T-CFG", "a bad line skipped instead of refusing the file"),
 ("X3", X, "if (df_line[k - 1u] != 0u && k > out->ext && (first == 0u", "if (df_line[k - 1u] != 0u && k > 3u && (first == 0u", "T-CFG", "dfK with K > N accepted"),
 ("X4", X, "                e--;                                 /* one CR immediately before the LF is ignored */", "                ;", "T-CFG", "CR not stripped"),
 ("X5", M, "#ifdef AM_EXT_DRIVES\n        ks_xd_boot_stop();                    /* R0571 (ADR-0092 D3.1; spec 3.1): the card's first stop, before the composition */\n#endif\n", "", "T-BOOT", "the configuration read moved after guest_run_kickstart (here: its call removed from before it)", ("#ifdef AM_CORES_FLIP\n        fc_stop();", "#ifdef AM_EXT_DRIVES\n        ks_xd_boot_stop();\n#endif\n#ifdef AM_CORES_FLIP\n        fc_stop();")),
 ("X6", "src/hal/rpi4/guest.c", "    if (am_machine_init_with_profile(m, g_ks_profile != NULL ? g_ks_profile : &am_machine_profile_a500_pal) != AM_OK) {", "    if (am_machine_init_with_profile(m, &am_machine_profile_a500_pal) != AM_OK) {", "T-BOOT", "guest.c composes with a500_pal regardless of the setter"),
 ("X7", S, "    g.r = &g.rec[rec];\n    if (!g.r->loaded) {", "    g.r = &g.rec[0];\n    if (!g.r->loaded) {", "T-STOR", "the records shared: write_sectors_rec ignores rec"),
 ("X8", S, "    g.r = &g.rec[rec];\n    g.r->loaded = 0;", "    g.r = &g.rec[rec];\n    for (i = 0u; i < AM_STORAGE_RECS; i++) { g.rec[i].loaded = 0; g.rec[i].n_sectors = 0u; }\n    g.r->loaded = 0;", "T-STOR", "a load resets every record"),
 ("X9", S, "    c = (uint32_t)g.fil.obj.sclust;", "    c = 2166136261u; for (i = 0u; name[i] != '\\0'; i++) { c = (c ^ (uint8_t)name[i]) * 16777619u; }", "T-STOR", "identify by exact name instead of cluster"),
 ("X10", M, "        for (j = 0u; j < k && other < 0; j++) {", "        for (j = 1u; j < k && other < 0; j++) {", "T-PON", "the power-on check against DF0 dropped"),
 ("X11", M, "        for (j = 0u; j < k && other < 0; j++) {", "        for (j = 0u; j < 1u && other < 0; j++) {", "T-PON", "the check against the lower drives dropped"),
 ("X12", M, "    if (rc == AM_STORAGE_OK && other == 0) {\n        return 0;\n    }", "    if (1) {\n        return 0;\n    }", "T-PON", "the gesture's check dropped (T-SWAP-XD)"),
 ("X13", M, "    if (prev < s->count) {\n        (void)am_disk_select_set_current(s, s->name[prev]);\n    }\n    return 1;", "    (void)prev;\n    return 1;", "T-PON", "the gesture's refusal without the current restore (T-SWAP-XD)"),
 ("X14", M, "    if (am_disk_swap_busy(&g_swap)) {", "    if (am_disk_swap_busy(&g_swap) && g_swap_unit == unit) {", "T-PON", "one countdown per unit (T-SWAP-XD)"),
 ("X15", M, "    for (k = 1u; k <= g_xd_n; k++) {\n        am_disk_io_publish(&g_xd_io[k - 1u], m);\n        ks_xd_persist_unit(k);\n    }", "    (void)k; (void)m;", "T-PON", "the tail persists DF0 only (T-W1)"),
 ("X16", M, "    am_disk_io_publish(&g_disk_io, &g_machine);\n    ks_persist();\n#ifdef AM_EXT_DRIVES\n    ks_xd_field_tail(&g_machine);", "#ifdef AM_EXT_DRIVES\n    ks_xd_field_tail(&g_machine);\n#endif\n    am_disk_io_publish(&g_disk_io, &g_machine);\n    ks_persist();\n#ifdef AM_EXT_DRIVES", "T-PON", "DF1 published and persisted before DF0 (T-W1)"),
 ("X17", M, "            st = am_disk_io_insert(&g_xd_io[k - 1u], m);                               /* (e) */\n            t_ins = ks_now_us(NULL) - t_ins;\n            if (st == AM_OK) {\n                uart0_puts(\" inserted\\n\");\n                if (am_inrec_bm_format_unit(", "            if (am_inrec_bm_format_unit(bm, sizeof bm, k, am_machine_medium_id_unit(m, k), 0u) > 0) { uart0_puts(bm); }\n            st = am_disk_io_insert(&g_xd_io[k - 1u], m);                               /* (e) */\n            t_ins = ks_now_us(NULL) - t_ins;\n            if (st == AM_OK) {\n                uart0_puts(\" inserted\\n\");\n                if (am_inrec_bm_format_unit(", "HASH10", "[BM] df1 emitted before the insert's success test"),
 ("X18", "tools/board_compare.sh", "    XDA=(--machine-profile \"$(printf '%s\\n' \"${XDS}\" | head -1 | cut -c4-)\" \"${XDA[@]}\")", "    XDA=(--machine-profile a500_pal_df1_df2 \"${XDA[@]}\")", "T-HASH", "board_compare.sh ignores the [XD] profile (replays another)"),
 ("X19", "tools/refexport/refexport.c", "    for (i = 0; i < 3; i++) {\n        size_t xl = 0;\n        if (!opt->adf_df[i]) continue;", "    if (opt->adf_df[0]) (void)am_machine_step(&s->m);\n    for (i = 0; i < 3; i++) {\n        size_t xl = 0;\n        if (!opt->adf_df[i]) continue;", "T-RX", "refexport_xd inserts DF1 after the first step"),
 ("X19h", "tools/refexport/refexport.c", "    for (i = 0; i < 3; i++) {\n        size_t xl = 0;\n        if (!opt->adf_df[i]) continue;", "    if (opt->adf_df[0]) (void)am_machine_step(&s->m);\n    for (i = 0; i < 3; i++) {\n        size_t xl = 0;\n        if (!opt->adf_df[i]) continue;", "T-HASH", "X19's edit judged by T-HASH (the board order)"),
 ("X19b", "tools/refexport/refexport.c", "    for (i = 0; i < 3; i++) {\n        size_t xl = 0;\n        if (!opt->adf_df[i]) continue;", "    if (opt->adf_df[0]) { unsigned long z; for (z = 0; z < 200000ul; z++) (void)am_machine_step(&s->m); }\n    for (i = 0; i < 3; i++) {\n        size_t xl = 0;\n        if (!opt->adf_df[i]) continue;", "T-RX", "refexport_xd inserts DF1 after many steps (a field and more)"),
 ("X20", "tools/check_rpi4_boot_image.sh", "        BSS_MAX=$(( 8388608 + GM_SIZE - 1486112 + XD_SIZE ))", "        BSS_MAX=$(( 8388608 + GM_SIZE - 1486112 ))", "BOOTIMG", "the .bss bound's XD term dropped (T-BSS)"),
 ("X21", M, "    stop_start_us = ks_now_us(NULL);\n    if (!g_xd_sd_ok) {\n        return;\n    }\n#else", "    stop_start_us = ks_now_us(NULL);\n    if (!g_xd_sd_ok) {\n        return;\n    }\n    (void)am_sd_rpi4_init(&g_sd);\n#else", "T-BOOT", "the SD initialised twice"),
 ("X22", M, "    if (rc == AM_STORAGE_OK && other == 0) {\n        return 0;\n    }", "    if (other == 0) {\n        return 0;\n    }", "T-PON", "an identify failure lets the swap proceed (T-SWAP-XD)"),
 ("X23", M, "    g_xd_ident[g_swap_unit] = am_storage_rec_identity(g_swap_unit);   /* spec 7.3: set at a successful insert */", "    g_xd_ident[g_swap_unit] = am_storage_rec_identity(g_swap_unit);\n    (void)am_disk_select_set_current(kbd_input_disk_select(), name);", "T-PON", "a DF1 insert writes DF0's current (T-SWAP-XD)"),
 ("X24", M, "    g_xd_ident[g_swap_unit] = am_storage_rec_identity(g_swap_unit);   /* spec 7.3: set at a successful insert */", "    g_xd_ident[g_swap_unit] = am_storage_rec_identity(g_swap_unit);\n    g_df0_drive = (uint8_t)AM_DM_DRIVE_CATALOGUED;", "T-PON", "a DF1 insert writes g_df0_drive (T-SWAP-XD)"),
 ("X25", M, "        if (g_swap_unit == 0u) {   /* spec 7.2a: D6's restore only when the pending target is DF0 */", "        if (1) {", "T-PON", "a DF0 busy refusal during DF1's countdown restores DF1's name (T-SWAP-XD)"),
 ("X26", M, "    gov_prime();\n    return AM_DM_OUT_ARMED;", "    gov_prime();\n    if (unit != 0u) ks_dm_apply(0u, AM_DM_OUT_ARMED);\n    return AM_DM_OUT_ARMED;", "T-PON", "a DF1 outcome passed to ks_dm_apply (T-SWAP-XD)", ("static uint8_t  g_swap_unit;        /* [driver] the countdown's target drive", "static void ks_dm_apply(uint32_t prev, am_dm_outcome_t o);\nstatic uint8_t  g_swap_unit;        /* [driver] the countdown's target drive")),
 ("X27", M, "#ifdef AM_EXT_DRIVES\n        ks_xd_poweron(m);        /* R0571 (C-3 a, spec 6.1): DF1-DF3's power-on loads whatever DF0's outcome */\n#endif\n", "", "T-PON", "the power-on loop skipped after a DF0 load failure (C-3 a)"),
 ("X28", M, "        if (am_storage_identify(&g_ks_bd, &g_ks_env, name, &id) != AM_STORAGE_OK) {   /* (b) */", "        (void)am_storage_load(&g_ks_bd, &g_ks_env, name, NULL, 0u);\n        if (am_storage_identify(&g_ks_bd, &g_ks_env, name, &id) != AM_STORAGE_OK) {   /* (b) */", "BOOTIMG", "a second read route to the card"),
 ("X28b", M, "    uint64_t t0 = ks_now_us(NULL);\n    int rc = am_storage_identify(&g_ks_bd, &g_ks_env, want, &id);", "    uint64_t t0 = ks_now_us(NULL);\n    int rc = am_storage_identify(&g_ks_bd, &g_ks_env, want, &id);\n    (void)am_storage_identify(&g_ks_bd, &g_ks_env, want, &id);", "BOOTIMG", "a third am_storage_identify call"),
 ("X28c", M, "        if (am_storage_identify(&g_ks_bd, &g_ks_env, name, &id) != AM_STORAGE_OK) {   /* (b) */", "        (void)am_storage_read_config(&g_ks_bd, &g_ks_env, g_xd_cfg_buf, AM_XD_CFG_MAX, &e);\n        if (am_storage_identify(&g_ks_bd, &g_ks_env, name, &id) != AM_STORAGE_OK) {   /* (b) */", "BOOTIMG", "a second am_storage_read_config call"),
 ("X29", M, "    uint64_t stop_us = am_disk_io_persist(ks_xd_io(unit));", "    uint64_t stop_us = am_disk_io_persist(ks_xd_io(unit));\n    (void)am_storage_write_sectors_rec(&g_ks_bd, unit, NULL, 0u, 1u);", "BOOTIMG", "a _rec write outside ks_card_write_u"),
 ("X30", S, "        \"no-identity\"", "        \"no_identity\"", "SPELL", "a storage code re-spelled"),
 ("X31", "src/machine/am_bus.c", None, None, "T-LIFE", "a scratch am_bus.c without am_bus_init's whole-bus memset"),
 ("C1", S, "    fr = f_read(&g.fil, buf, (UINT)size, &br);", "    fr = f_read(&g.fil, buf, (UINT)size, &br);\n    if (fr == FR_OK) { fr = f_read(&g.fil, buf, 0u, &br); }", "FATFS", "a third f_read site (the XD view's count)"),
 ("C2", M, "static void ks_xd_poweron(am_machine_t *m)\n{", "static void ks_xd_poweron(am_machine_t *m)\n{\n    { uint32_t q; (void)am_fb_rpi4_query_firmware_revision(&q); }", "MBOX", "a mailbox caller beyond the boot stop"),
 ("C3", M, "static void ks_xd_field_tail(am_machine_t *m)\n{\n    uint8_t k;\n", "static void ks_xd_field_tail(am_machine_t *m)\n{\n    uint8_t k;\n    g_swap_unit = 0u;\n", "CCO", "g_swap_unit written outside ks_disk_swap (row 19)"),
 ("C4", M, "_Static_assert(sizeof(am_machine_t) == 1524720u,   /* R0571 (ADR-0092 D9.2): the XD machine without AM_CORES, R0570's host figure [R0561's rebase, 2026-12-07 (ADR-0022 A1 D2: cia_lazy_debt, cia_lazy_left, +8 in am_chipset_t, 592 -> 600): was 1,524,704; the other three figures unchanged] */", "_Static_assert(sizeof(am_machine_t) >= 1u,   /* R0571 C4: the XD figure gone */", "CD4", "the XD arm's size assertion re-spelled"),
 ("C5", M, "/* the drive's instance: DF0's g_disk_io or DF1-DF3's */", "/* the drive's instance: DF0's g_disk_io or DF1-DF3's */\n#endif\nstatic int ks_xd_outside_an_arm;\n#ifdef AM_EXT_DRIVES", "OFFV", "a line outside an AM_EXT_DRIVES arm (spec 1.1)"),
]
def bus_nomemset(t):
    m = re.search(r"(am_status_t am_bus_init\([^)]*\)\s*\{.*?)(\n\s*memset\(\s*bus\s*,\s*0\s*,\s*sizeof\s*\*?\s*\(?\s*\*?\s*bus\s*\)?\s*\)\s*;)", t, re.S)
    if not m: return None
    return t[:m.start(2)] + "\n    /* R0571 X31: the whole-bus memset removed */" + t[m.end(2):]
res = []
for mu in MUT:
    mid, f, old, new, kind, what = mu[:6]
    if ONLY and mid not in ONLY: continue
    p = os.path.join(T, f); orig = open(p, encoding="utf-8").read()
    def report(r):   # [Gate 3 fix, recorded: every row is printed, the NOT APPLIED and BUILD FAILED ones included]
        res.append(r); print("  %-5s %-26s %-16s %s" % r, flush=True)
    if mid == "X31":
        mt = bus_nomemset(orig)
        if mt is None: report((mid, "NOT APPLIED", "am_bus_init's memset not found", what)); continue
    else:
        if orig.count(old) != 1: report((mid, "NOT APPLIED", "anchor found %d times" % orig.count(old), what)); continue
        mt = orig.replace(old, new)
        if len(mu) > 6:
            a, b = mu[6]
            if mt.count(a) != 1: report((mid, "NOT APPLIED", "second anchor found %d times" % mt.count(a), what)); continue
            mt = mt.replace(a, b)
    open(p, "w", encoding="utf-8").write(mt)
    try:
        tg, cmd = K[kind]
        if kind == "BOOTIMG" and not XDELF: report((mid, "NOT RUN", "R0571_XD_ELF not set", what)); continue
        if tg:
            if mid == "X31": tg = ["r0571_xd_life"]
            if build(tg, os.path.join(OUT, "mut_%s_build.log" % mid)) != 0:
                report((mid, "BUILD FAILED - not a kill", kind, what)); continue
        rc = sh(cmd, os.path.join(OUT, "mut_%s_run.log" % mid))
        report((mid, "KILLED" if rc != 0 else "SURVIVED", "%s exit %d" % (kind, rc), what))
    finally:
        open(p, "w", encoding="utf-8").write(orig)
# restore the builds to the unmutated tree
build(["test_xd_config", "test_xd_storage", "test_xd_driver", "refexport_xd", "test_xd_hash", "r0571_xd_life"], os.path.join(OUT, "mut_rebuild.log"))
killed = sum(1 for r in res if r[1] == "KILLED")
print("mutate_r0571: %d run, %d killed, %d not killed" % (len(res), killed, len(res) - killed))
sys.exit(0 if killed == len(res) else 1)
PY
