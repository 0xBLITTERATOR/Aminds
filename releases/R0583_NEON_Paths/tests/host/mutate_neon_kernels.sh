#!/usr/bin/env bash
#
# R0583 THE KERNEL MUTANTS (specs/neon_paths.md revision 4, NP-11: MD1-MD20, MP1-MP15, MS22). Model in force: Opus 5.5. Gate 3, 2026-12-08.
#
# Each mutant is ONE defect in a COPY of src/machine/am_den_neon.S, am_pa_neon.S, am_denise.c or am_paula.c; T-DEN-DIFF (test_den_spr_neon.c)
# or T-PA-DIFF (test_pa_tap_neon.c) is built against the copy (gcc, the host's assembler: the same .S text the image assembles) and run
# --quick, then in full if the quick run passes; the mutant is KILLED iff the test exits non-zero. M0D and M0P (no edit) must PASS. A pattern
# that is not found exactly as often as declared stops the runner (exit 3: never a silent survivor). Every part that fails is printed for the
# record, so the run also shows WHICH test kills each mutant - (g), den_sprites' own selftest comparator (the one T-REPLAY arms), among them.
#   mutate_neon_kernels.sh [id ...]     (no argument: all)
# Exit 0 iff M0D and M0P pass and every other mutant is killed.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
export R0583_ROOT="${ROOT}" R0583_HERE="${HERE}"
exec python3 -I - "$@" <<'PY'
import os, shutil, subprocess, sys, tempfile
ROOT = os.environ["R0583_ROOT"]; HERE = os.environ["R0583_HERE"]
SM = os.path.join(ROOT, "src", "machine")
DEN_S, PA_S = "am_den_neon.S", "am_pa_neon.S"
CF = ["-O2", "-std=c17", "-Wall", "-Wextra", "-Werror"]

def rm(path):   # remove (L) a line holding <path> exactly once
    return ("del", path)

M = {}
def mk(id, side, what, *edits):
    M[id] = (side, what, edits)

# ---------------------------------------------------------------- Denise (NP-11)
D = DEN_S
mk("M0D", "D", "no edit")
mk("MD1", "D", "pos & 0xFF dropped", (D, "    bic     v0.8h, #0xff, lsl #8                 // position & 0x00FF\n", "", 1))
mk("MD2", "D", "ctl & 1 dropped", (D, "    and     v1.16b, v1.16b, v16.16b              // control & 1\n", "", 1))
mk("MD3", "D", "armed ignored", (D, "    and     v0.16b, v0.16b, v5.16b               // the match, halfword mask\n", "", 1))
mk("MD4", "D", "armed compared == 1 (killed only by armed bytes 2..255)",
   (D, "    cmtst   v5.8b, v5.8b, v5.8b  ", "    movi    v16.8b, #0x1\n    cmeq    v5.8b, v5.8b, v16.8b  ", 1))
mk("MD5", "D", "c + 1", (D, "    dup     v17.8h, w3                           // c, its low 16 bits in every lane\n",
                         "    dup     v17.8h, w3\n    movi    v16.8h, #0x1\n    add     v17.8h, v17.8h, v16.8h\n", 1))
mk("MD6a", "D", "reload 15", (D, "    movi    v19.8b, #0x10", "    movi    v19.8b, #0x0f", 1))
mk("MD6b", "D", "reload 17", (D, "    movi    v19.8b, #0x10", "    movi    v19.8b, #0x11", 1))
mk("MD7", "D", "shift without the counter gate", (D, "    sxtl    v21.8h, v20.8b  ", "    movi    v21.2d, #0xffffffffffffffff  ", 1))
mk("MD8", "D", "output bits swapped", (D, "    ushr    v22.8h, v3.8h, #15\n", "    ushr    v22.8h, v2.8h, #15\n", 1),
   (D, "    ushr    v23.8h, v2.8h, #15\n", "    ushr    v23.8h, v3.8h, #15\n", 1))
mk("MD9", "D", "out not masked by act", (D, "    and     v22.8b, v22.8b, v20.8b               // 0 where the counter is 0: the scalar's else branch (E5)\n", "", 1))
mk("MD10", "D", "counter not decremented", (D, "    add     v4.8b, v4.8b, v20.8b                 // counter + 0xFF", "    // counter + 0xFF", 1))
mk("MD11", "D", "shifter b not shifted", (D, "    bit     v3.16b, v25.16b, v21.16b             // shifter b := b << 1     where active\n", "", 1))
mk("MD12", "D", "odd q runs the even work", (D, "    tbnz    w2, #0, 1f  ", "    nop  ", 1))
mk("MD13", "D", "presence bit table reversed", (D, ".byte   1, 2, 4, 8, 16, 32, 64, 128", ".byte   128, 64, 32, 16, 8, 4, 2, 1", 1))
mk("MD14", "D", "presence from the previous out",
   (D, "    ldr     d4, [x1, #AM_DENN_B2_LEFT]           // counters\n", "    ldr     d4, [x1, #AM_DENN_B2_LEFT]\n    ldr     d27, [x1, #AM_DENN_B2_OUT]\n", 1),
   (D, "    b       2f\n1:", "    mov     v22.16b, v27.16b\n    b       2f\n1:", 1))
mk("MD15", "D", "the early exit returns sprite_rgb", ("am_denise.c", "    *out_present = present;\n    if (present == 0u) {\n        return rgb;\n    }\n#else",
                                                     "    *out_present = present;\n    if (present == 0u) {\n        return sprite_rgb;\n    }\n#else", 1))
mk("MD16", "D", "the early exit omits *out_present", ("am_denise.c", "    *out_present = present;\n    if (present == 0u) {\n        return rgb;\n    }\n#else",
                                                     "    if (present == 0u) {\n        return rgb;\n    }\n    *out_present = present;\n#else", 1))
mk("MD17", "D", "armed mask widened with UXTL", (D, "    sxtl    v5.8h, v5.8b  ", "    uxtl    v5.8h, v5.8b  ", 1))
mk("MD18", "D", "left + 1", (D, "    add     v4.8b, v4.8b, v20.8b  ", "    sub     v4.8b, v4.8b, v20.8b  ", 1))
mk("MD19", "D", "BIT/BIF swapped (the old value where the data word belongs)", (D, "    bit     v2.16b, v6.16b, v0.16b  ", "    bif     v2.16b, v6.16b, v0.16b  ", 1))
mk("MD20", "D", "the kernel also called on a quiet period", ("am_denise.c", "    if (den->den_spr_quiet != 0u\n#ifdef AM_DENISE_SPRQ_SELFTEST",
                                                             "    (void)am_den_spr_step_neon(&den->spr_pos[0], &den->spr_sr_a[0], q, c);\n    if (den->den_spr_quiet != 0u\n#ifdef AM_DENISE_SPRQ_SELFTEST", 1))
mk("MS22a", "D", "q's bit 32 read (a bit above the narrow argument)", (D, "    tbnz    w2, #0, 1f  ", "    orr     x10, x2, x2, lsr #32\n    tbnz    x10, #0, 1f  ", 1))
mk("MS22b", "D", "c's bits 16-31 read", (D, "    dup     v17.8h, w3  ", "    orr     w3, w3, w3, lsr #16\n    dup     v17.8h, w3  ", 1))

# ---------------------------------------------------------------- Paula (NP-11)
P = PA_S
mk("M0P", "P", "no edit")
mk("MP1", "P", "side map L,R,L,R", (P, "    rev64   v1.4h, v0.4h  ", "    rev64   v1.2s, v0.2s  ", 1))
mk("MP2", "P", "volume not masked with 0x7F", (P, "    and     v1.8b, v1.8b, v2.8b                  // masked = volume & 0x7F\n", "", 1))
mk("MP3a", "P", "UMIN with 63", (P, "    movi    v3.4h, #0x40", "    movi    v3.4h, #0x3f", 1))
mk("MP3b", "P", "the volume clamp missing", (P, "    umin    v1.4h, v1.4h, v3.4h                  // masked > 64 ? 64 : masked\n", "", 1))
mk("MP4a", "P", "rounding constant 0", (P, ".quad   (1 << (AUD_FLT_Q - 1)), (1 << (AUD_FLT_Q - 1))", ".quad   0, 0", 1))
mk("MP4b", "P", "rounding constant 2^30", (P, ".quad   (1 << (AUD_FLT_Q - 1)), (1 << (AUD_FLT_Q - 1))", ".quad   (1 << AUD_FLT_Q), (1 << AUD_FLT_Q)", 1))
mk("MP5", "P", "SMLAL where SMLSL belongs (a1)", (P, "    smlsl   v16.2d, v7.2s, \\ka12\\().2s", "    smlal   v16.2d, v7.2s, \\ka12\\().2s", 1))
mk("MP6", "P", "section state not shifted (x2 := x2)", (P, "    zip1    v18.2s, \\in\\().2s, v6.2s             // LEFT  {st[0], st[1]} := {x, x1}\n",
                                                        "    zip1    v18.2s, \\in\\().2s, v6.2s\n    mov     v18.s[1], v4.s[1]\n", 1))
mk("MP7", "P", "lanes swapped (L state fed to R)", (P, "    zip1    v6.4s, v4.4s, v5.4s", "    zip1    v6.4s, v5.4s, v4.4s", 1),
   (P, "    zip2    v7.4s, v4.4s, v5.4s", "    zip2    v7.4s, v5.4s, v4.4s", 1))
mk("MP8", "P", "final clamp dropped", (P, "    smax    v17.2s, v17.2s, v18.2s               // if (y < -32768) y = -32768\n", "", 1),
   (P, "    smin    v17.2s, v17.2s, v19.2s               // if (y > 32767) y = 32767 (the two bounds are disjoint: the order is free)\n", "", 1))
mk("MP9", "P", "sections applied in the other order", (P, "    pa_biquad v0, v17, AM_PAN_BQ_L0, AM_PAN_BQ_R0, v24, v25, v28", "    pa_biquad v0, v17, AM_PAN_BQ_L0, AM_PAN_BQ_R0, v26, v27, v29", 1),
   (P, "    pa_biquad v17, v0, AM_PAN_BQ_L1, AM_PAN_BQ_R1, v26, v27, v29", "    pa_biquad v17, v0, AM_PAN_BQ_L1, AM_PAN_BQ_R1, v24, v25, v28", 1))
mk("MP10", "P", "the pole's k1 fed the CURRENT input", (P, "    smlal   v16.2d, v6.2s, v23.2s", "    smlal   v16.2d, v0.2s, v23.2s", 1))
mk("MP11", "P", "final shift 11", (P, "    srshr   v17.2s, v17.2s, #AUD_FLT_SHIFT", "    srshr   v17.2s, v17.2s, #11", 1))
mk("MP12", "P", "the kernel runs before the ring-full test", ("am_paula.c", "#ifdef AM_SIMD_NEON\n            am_pa_tap_neon(&p->aud_flt_bq[0][0][0], &e->outsample[0], &fl, &fr);\n#else",
                                                             "#ifdef AM_SIMD_NEON\n#else", 1),
   ("am_paula.c", "            if (free_slots == 0u) {\n                /* stop BEFORE",
    "#ifdef AM_SIMD_NEON\n            am_pa_tap_neon(&p->aud_flt_bq[0][0][0], &e->outsample[0], &fl, &fr);\n#endif\n            if (free_slots == 0u) {\n                /* stop BEFORE", 1))
mk("MP13", "P", "SRSHR replaced by SSHR", (P, "    srshr   v17.2s, v17.2s, #AUD_FLT_SHIFT", "    sshr    v17.2s, v17.2s, #AUD_FLT_SHIFT", 1))
mk("MP14a", "P", "SHRN by 29", (P, "v16.2d, #AUD_FLT_Q", "v16.2d, #29", 2))
mk("MP14b", "P", "SHRN by 31", (P, "v16.2d, #AUD_FLT_Q", "v16.2d, #31", 2))
mk("MP15", "P", "SQRSHRN used (also a scan-level mutant: T-ALLOW, mutate_r0583_structure.sh)", (P, "    shrn    ", "    sqrshrn ", 2))

ids = sys.argv[1:] or list(M)
W = tempfile.mkdtemp(prefix="r0583_kmut.", dir=os.environ.get("TMPDIR"))
rc = 0
print("=== R0583 kernel mutants (%d) ===" % len(ids))
try:
    for id in ids:
        if id not in M:
            print("unknown mutant %s" % id); sys.exit(2)
        side, what, edits = M[id]
        d = os.path.join(W, id); os.makedirs(d)
        files = {}
        for f, old, new, n in edits:
            src = files.get(f) or open(os.path.join(SM, f), encoding="utf-8").read()
            if src.count(old) != n:
                print("  RUNNER ERROR %s: pattern found %d time(s), want %d, in %s: %r" % (id, src.count(old), n, f, old[:60])); sys.exit(3)
            files[f] = src.replace(old, new)
        for f, t in files.items():
            open(os.path.join(d, f), "w", encoding="utf-8").write(t)
        if side == "D":
            S = os.path.join(d, DEN_S) if DEN_S in files else os.path.join(SM, DEN_S)
            srcs = [os.path.join(HERE, "test_den_spr_neon.c"), S, os.path.join(HERE, "r0583_den_shim.S")]
        else:
            S = os.path.join(d, PA_S) if PA_S in files else os.path.join(SM, PA_S)
            srcs = [os.path.join(HERE, "test_pa_tap_neon.c"), S]
        exe = os.path.join(d, "t")
        b = subprocess.run(["gcc", *CF, "-I", d, "-I", SM, "-I", os.path.join(ROOT, "include"), *srcs, "-o", exe], capture_output=True, text=True)
        if b.returncode != 0:
            print("  [FAIL] %s (%s): the mutant does not BUILD - a runner error, not a kill: %s" % (id, what, b.stderr.strip()[:300])); rc = 1; continue
        r = subprocess.run([exe, "--quick"], capture_output=True, text=True)
        mode = "--quick"
        if r.returncode == 0 and not id.startswith("M0"):
            r = subprocess.run([exe], capture_output=True, text=True); mode = "full"
        fails = [l for l in (r.stdout + r.stderr).split("\n") if l.startswith("[FAIL]")]
        parts = sorted(set(l.split(":")[0].replace("[FAIL] ", "") for l in fails if not l.startswith("[FAIL] T-DEN-DIFF: ") and not l.startswith("[FAIL] T-PA-DIFF: ")))
        if id.startswith("M0"):
            if r.returncode == 0:
                print("  [PASS] %s (%s): passes (%s)" % (id, what, mode))
            else:
                print("  [FAIL] %s (%s): the unmutated build FAILS: %s" % (id, what, fails[:2])); rc = 1
        elif r.returncode != 0:
            print("  [PASS] %s (%s): KILLED (%s) by %s" % (id, what, mode, "; ".join(parts) or "exit %d" % r.returncode))
        else:
            print("  [FAIL] %s (%s): SURVIVED both the quick and the full run" % (id, what)); rc = 1
finally:
    if W.startswith(os.environ.get("TMPDIR", "/tmp")):
        shutil.rmtree(W, ignore_errors=True)
print("=== R0583 kernel mutants: %s ===" % ("PASS" if rc == 0 else "FAIL"))
sys.exit(rc)
PY
