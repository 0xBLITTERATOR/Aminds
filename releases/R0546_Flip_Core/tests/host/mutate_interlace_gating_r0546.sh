#!/usr/bin/env bash
#
# mutate_interlace_gating_r0546.sh - R0546 Gate 3 part B (ADR-0084 D6.1; specs/flip_core.md 12.3): the mutants of the AMENDED
# tests/check_interlace_gating.sh (R0488's check, amended where it lives for ks_cut's second spelling of the lace gate). Each mutant edits a scratch
# copy of src/hal/rpi4/main.c and must make the check FAIL: ks_cut's gate changed; ks_cut's set_field moved after the gate; ks_cut taken out of
# #ifdef AM_CORES_FLIP_CUT; gov_present_gated's gate changed. Usage: bash mutate_interlace_gating_r0546.sh   (exit 0 iff every mutant is killed)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_igm.XXXXXX")"; trap 'rm -rf "${X}"' EXIT   # (no exec below: the trap must run)
mkdir -p "${X}/tests" "${X}/src/hal/rpi4" "${X}/releases/R0488_Interlace_Presentation/tests/host"
cp "${ROOT}/tests/check_interlace_gating.sh" "${X}/tests/"; cp "${ROOT}/src/hal/rpi4/am_fb_rpi4.c" "${X}/src/hal/rpi4/"
cp "${ROOT}/releases/R0488_Interlace_Presentation/tests/host/test_interlace_presentation.c" "${X}/releases/R0488_Interlace_Presentation/tests/host/"
python3 -I -B - "${X}" "${ROOT}/src/hal/rpi4/main.c" <<'PY'
import subprocess, sys
X, main = sys.argv[1], sys.argv[2]
src = open(main).read()
open(X + "/src/hal/rpi4/main.c", "w").write(src)
r = subprocess.run(["bash", X + "/tests/check_interlace_gating.sh"], capture_output=True, text=True)
print("  [%s] identity: the check passes on the unmutated text" % ("PASS" if r.returncode == 0 else "FAIL"))
bad = r.returncode != 0
muts = {
    "ks_cut's gate changed": ("    if (!lace || lof) {\n        (void)fc0_cut", "    if (!lace) {\n        (void)fc0_cut"),
    # [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17: ks_cut's gate block now holds the panel's latch after fc0_cut (D4.3, under #ifdef AMINDS_DISK_MENU), so
    #  the anchor carries it; the mutant still moves set_field after the whole gate. Was: the block's fc0_cut line and its closing brace only.]
    "ks_cut's set_field after the gate": ("    am_fb_rpi4_set_field(fb, lace, lof);\n    if (!lace || lof) {\n        (void)fc0_cut(&fb->fc, &g_flip_shared.pub, &g_flip_shared.back);\n#ifdef AMINDS_DISK_MENU\n        am_fb_rpi4_panel_latch(fb);   /* R0564 (ADR-0086 D4.3): the panel's latch, once per presentation unit */\n#endif\n    }",
                                          "    if (!lace || lof) {\n        (void)fc0_cut(&fb->fc, &g_flip_shared.pub, &g_flip_shared.back);\n#ifdef AMINDS_DISK_MENU\n        am_fb_rpi4_panel_latch(fb);   /* R0564 (ADR-0086 D4.3): the panel's latch, once per presentation unit */\n#endif\n    }\n    am_fb_rpi4_set_field(fb, lace, lof);"),
    "ks_cut outside #ifdef AM_CORES_FLIP_CUT": ("#ifdef AM_CORES_FLIP_CUT\n/*\n * R0546 Gate 3 part B (ADR-0084 D6.1, D6.2; SPEC 6.2): THE CUT AT THE FIELD MARKER",
                                                "#if 1\n/*\n * R0546 Gate 3 part B (ADR-0084 D6.1, D6.2; SPEC 6.2): THE CUT AT THE FIELD MARKER"),
    "gov_present_gated's gate changed": ("    if (!lace || lof) {\n#ifdef AM_CORES_FLIP\n        if (!g_fc_active)", "    if (!lace) {\n#ifdef AM_CORES_FLIP\n        if (!g_fc_active)"),
}
for k, (a, b) in muts.items():
    if src.count(a) != 1:
        print("  [FAIL] cannot plant '%s'" % k); bad = True; continue
    open(X + "/src/hal/rpi4/main.c", "w").write(src.replace(a, b))
    r = subprocess.run(["bash", X + "/tests/check_interlace_gating.sh"], capture_output=True, text=True)
    killed = r.returncode != 0
    print("  [%s] mutant '%s' %s" % ("PASS" if killed else "FAIL", k, "KILLED: " + next((l.strip() for l in r.stdout.splitlines() if "[FAIL]" in l), "") if killed else "SURVIVED"))
    bad = bad or not killed
print("mutate_interlace_gating_r0546: %s" % ("every mutant killed" if not bad else "FAILURES above"))
sys.exit(1 if bad else 0)
PY
exit $?
