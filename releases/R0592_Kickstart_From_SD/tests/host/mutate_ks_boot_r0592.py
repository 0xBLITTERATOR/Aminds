# mutate_ks_boot_r0592.py - R0592 B7's mutants K1..K6 (see check_ks_boot.sh's header): each makes a scratch copy of src/hal/rpi4/main.c with ONE exact replacement and
# requires check_ks_boot.sh (AMINDS_CHECK_ROOT = the scratch tree) to FAIL the named row. The unmutated tree must pass first. Usage: mutate_ks_boot_r0592.py <root> <check script>
import os, shutil, subprocess, sys, tempfile
root, chk = sys.argv[1], sys.argv[2]
def run(r):
    p = subprocess.run(["bash", chk], env=dict(os.environ, AMINDS_CHECK_ROOT=r), capture_output=True, text=True)
    return p.returncode, p.stdout
rc, out = run(root)
if rc != 0:
    print("  [FAIL] the unmutated tree does not pass"); sys.exit(1)
print("  [PASS] the unmutated tree passes")
CALL = "        if (!ks_rom_step(ks_card_stop())) {\n            return;\n        }\n#ifdef AM_EXT_DRIVES\n        ks_xd_boot_stop();"
MUT = [
 ("K1", "the drives.txt read moved before the ROM step", CALL,
  "#ifdef AM_EXT_DRIVES\n        ks_xd_boot_stop();\n#endif\n        if (!ks_rom_step(ks_card_stop())) {\n            return;\n        }\n#ifdef AM_EXT_DRIVES\n        (void)0;", ("B7a", "B7c")),
 ("K2", "the refusal no longer returns", "        if (!ks_rom_step(ks_card_stop())) {\n            return;\n        }", "        if (!ks_rom_step(ks_card_stop())) {\n            (void)0;\n        }", ("B7a",)),
 ("K3", "guest_set_kickstart_rom hoisted before the known-list check", "    am_sha256_final(&sha, digest);\n    t2 = ks_now_us(NULL);",
  "    am_sha256_final(&sha, digest);\n    guest_set_kickstart_rom(g_ks_rom_buf, len, g_ks_rom_hex);\n    t2 = ks_now_us(NULL);", ("B7d",)),
 ("K4", "a second configuration read inside ks_rom_step", "    t0 = ks_now_us(NULL);\n    rc = am_storage_read_rom(",
  "    t0 = ks_now_us(NULL);\n    (void)am_storage_read_config(&g_ks_bd, &g_ks_env, g_ks_rom_buf, 16u, &len);\n    rc = am_storage_read_rom(", ("B7b",)),
 ("K5", "the card stop's verdict ignored", "if (!ks_rom_step(ks_card_stop())) {", "if (!ks_rom_step(1)) {", ("B7a",)),
 ("K6", "the ROM handed to the stage on the refusal path as well", "refuse:\n    uart0_puts(\"[KSROM] STOPPED",
  "refuse:\n    guest_set_kickstart_rom(g_ks_rom_buf, len, g_ks_rom_hex);\n    uart0_puts(\"[KSROM] STOPPED", ("B7d",)),
]
bad = 0
for mid, why, a, b, rows in MUT:
    w = tempfile.mkdtemp(prefix="ksboot_", dir=os.environ.get("TMPDIR", "/tmp"))
    try:
        os.makedirs(w + "/src/hal/rpi4")
        s = open(root + "/src/hal/rpi4/main.c", encoding="utf-8").read()
        if s.count(a) != 1:
            print("  [FAIL] %s: anchor found %d times (the mutant cannot be made)" % (mid, s.count(a))); bad += 1; continue
        open(w + "/src/hal/rpi4/main.c", "w", encoding="utf-8").write(s.replace(a, b))
        rc, out = run(w)
        failed = {l.split()[1] for l in out.splitlines() if l.startswith("  [FAIL]")}
        if rc != 0 and all(r in failed for r in rows):
            print("  [PASS] %s KILLED (%s): fails %s" % (mid, why, ", ".join(sorted(failed))))
        else:
            print("  [FAIL] %s SURVIVED or fails the wrong rows (%s): rc %d, failed %s, want %s" % (mid, why, rc, sorted(failed), rows)); bad += 1
    finally:
        shutil.rmtree(w, ignore_errors=True)
print("R0592 B7 MUTANTS: %s" % ("ALL KILLED" if not bad else "%d PROBLEM(S)" % bad))
sys.exit(1 if bad else 0)
