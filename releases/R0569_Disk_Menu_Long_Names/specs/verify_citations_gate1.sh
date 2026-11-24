#!/usr/bin/env bash
# verify_citations_gate1.sh - R0569 Gate 1: re-greps every file:line that ADR-0086 Amendment A2 and specs/long_names.txt cite.
# Run from any worktree of the repository, at the base tree (the src/ rows are of the tree before the Gate 3 edits; run it at the Gate 1 commit):
#   bash releases/R0569_Disk_Menu_Long_Names/specs/verify_citations_gate1.sh
# Each row: file | first line | last line | a fixed string that must occur on a line in that range.
set -u
ROOT="$(git rev-parse --show-toplevel)"; cd "${ROOT}"
pass=0; fail=0
c() {
  local f="$1" a="$2" b="$3" s="$4"
  if [ ! -f "$f" ]; then echo "[FAIL] ${f}: no such file"; fail=$((fail+1)); return; fi
  if awk -v a="$a" -v b="$b" -v s="$s" 'NR>=a && NR<=b && index($0,s) {f=1} END{exit f?0:1}' "$f"; then
    echo "[PASS] ${f}:${a}-${b}  ${s}"; pass=$((pass+1))
  else echo "[FAIL] ${f}:${a}-${b}  ${s}"; fail=$((fail+1)); fi
}
FF=third_party/fatfs
c $FF/ffconf.h 141 141 "#define FF_MAX_LFN"
c $FF/ffconf.h 172 172 "#define FF_LFN_BUF"
c $FF/ffconf.h 104 104 "#define FF_CODE_PAGE"
c $FF/ff.h 271 271 "TCHAR	fname[FF_LFN_BUF + 1]"
S=src/hal/rpi4/am_storage_rpi4.c
c $S 47 47 "AM_STORAGE_PATH_MAX (sizeof(AM_STORAGE_DIR) + 1u + FF_MAX_LFN + 1u)"
c $S 49 51 "AM_STORAGE_LINE_MAX 512u"
c $S 719 719 "ln_strn(g.fno.fname, (size_t)FF_LFN_BUF)"
c $S 731 731 "entry(ctx, g.fno.fname"
c $S 870 870 "ln_strn(name, (size_t)FF_MAX_LFN)"
H=src/hal/rpi4/am_disk_select.h
c $H 54 56 "64 is that bound's own order"
c $H 60 60 "16,384 B against 6.9 MB"
c $H 66 66 "#define AM_DISK_SELECT_NAME    64u"
c $H 78 78 "char     name[AM_DISK_SELECT_MAX][AM_DISK_SELECT_NAME]"
c $H 104 104 "AM_DS_REFUSE_LONG if the name is 64 characters or more"
C=src/hal/rpi4/am_disk_select.c
c $C 14 14 "i < AM_DISK_SELECT_NAME"
c $C 65 67 "i >= (AM_DISK_SELECT_NAME - 1u)"
c $C 122 122 "char key[AM_DISK_SELECT_NAME]"
c $C 150 152 "i >= (AM_DISK_SELECT_NAME - 1u)"
M=src/hal/rpi4/am_disk_menu.c
c $M 409 409 "static void dm_put3"
c $M 534 534 "dm_put(out, AM_DM_NAME_COL, dm_entry(n, idx), AM_DM_COLS - AM_DM_NAME_COL)"
MH=src/hal/rpi4/am_disk_menu.h
c $MH 51 51 "AM_DM_COLS               80u"
c $MH 54 54 "AM_DM_NAME_COL           2u"
c $MH 167 167 "AM_DM_CELL_CUT  0x7Fu"
MC=src/hal/rpi4/main.c
c $MC 1889 1889 "static void ks_catalog_entry"
c $MC 1915 1915 "[R0564] not in the catalogue: "
c $MC 1927 1927 "static void ks_catalogue_boot(void)"
c $MC 2092 2092 "ks_catalogue_boot();"
c releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh 17 18 "that is placement, not structure"
c releases/R0564_Disk_Menu/specs/disk_menu_rev3.md 434 436 "A list-row name never needs the cut (2 + 63 <= 80)"
c releases/R0564_Disk_Menu/specs/disk_menu_rev3.md 481 483 "AM_DISK_SELECT_NAME\` stays 64u"
c releases/R0564_Disk_Menu/specs/disk_menu_rev3.md 483 490 "if the name is 64 or more characters"
c releases/R0564_Disk_Menu/tests/host/test_dm_catalogue.c 42 48 "63 characters accepted whole"
c releases/R0564_Disk_Menu/tests/host/test_dm_menu.c 248 248 "a 63-character name whole"
c docs/adr/0086-disk-menu.md 3 3 "Amendment A2 (R0569"
echo "citations: ${pass} PASS, ${fail} FAIL"
[ "${fail}" -eq 0 ]
