R0570 GATE 3 - check_cck_structure --verify ON THE SHIPPED CONFIGURATION (its base 836a7801 / sat 8d83b210, unmoved)

Command (the work tree at c856156b, git status clean), under the lock:
  TMPDIR=/home/francesco/aminds-build/tmp CCK_BASE_CACHE=/home/francesco/aminds-build/r0570-g3/cck_base_cache CCK_J=2 nice -n 19 \
      bash releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh --verify
--verify is REPORT-ONLY; the line read: "check_cck_structure: PASS". Output, verbatim:

=== R0563 check_cck_structure --verify (REPORT-ONLY, D-A3.8 (A3.3) item 4): tree /home/francesco/aminds-build/r0570-gate0-wt; base 836a7801fa16 (sat 8d83b2106298d5de...) ===
  [PASS] the compiler is the pinned one: aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203
  [PASS] the base (836a7801fa16, name r0565-f, spooky_town_fixed.adf) rebuilds to the pinned bytes: kernel8.img 8d83b2106298d5de... (R0565's sat c3 F Spooky image), ELF cf3d89b70b4c2451...
  [info] the candidate (name r0563a3-f, spooky_town_fixed.adf): kernel8.img de5a676181ac13538aef070c8c20fae9f58bb24c1951da9fb4a5db505804f872, ELF f24acb40460fa748d2bc4908d8b0a5f0bb20099371bd04e2f0b2da7fd86503fd
  [PASS] SC1 enter_one_cck.part.0: SAME STRUCTURE; 2800 instructions, the same masked sequence, all 539 internal branch targets equal
  [PASS] SC2 enter_one_cck.lto_priv.0: SAME STRUCTURE; 64 instructions, the same masked sequence, all 12 internal branch targets equal
  [PASS] SC2 enter_one_cck.constprop.0: SAME STRUCTURE; 72 instructions, the same masked sequence, all 13 internal branch targets equal
  [PASS] SC2 am_bus_present: SAME STRUCTURE; 340 instructions, the same masked sequence, all 61 internal branch targets equal
  [PASS] SC2 am_bus_settle.constprop.0: SAME STRUCTURE; 100 instructions, the same masked sequence, all 19 internal branch targets equal
  [PASS] SC2 am_bus_instruction_boundary.constprop.0: SAME STRUCTURE; 144 instructions, the same masked sequence, all 27 internal branch targets equal
  [PASS] SC2 am_bus_deliver_rows: SAME STRUCTURE; 260 instructions, the same masked sequence, all 39 internal branch targets equal
  [PASS] SC2 cores_spin.lto_priv.0: SAME STRUCTURE; 208 instructions, the same masked sequence, all 35 internal branch targets equal
  [PASS] SC2 bus_den_hand_over.lto_priv.0: SAME STRUCTURE; 228 instructions, the same masked sequence, all 16 internal branch targets equal
  [PASS] SC2 am_memory_read16: SAME STRUCTURE; 140 instructions, the same masked sequence, all 37 internal branch targets equal
  [PASS] SC2 am_memory_write16: SAME STRUCTURE; 128 instructions, the same masked sequence, all 34 internal branch targets equal
  [info] SC3 guest_run_kickstart.constprop.0: same structure; 1988 instructions, the same masked sequence, all 351 internal branch targets equal
  [info] SC3 am_bus_cpu_cycle: same structure; 220 instructions, the same masked sequence, all 37 internal branch targets equal
  [info] SC3 ks_field.lto_priv.0: 1796 -> 1800 instructions, 665 in changed regions
check_cck_structure: PASS (report-only mode: the candidate's per-colour-clock function and SC2's functions have the base's structure)

READING: R0570 adds nothing to a default image (identity_record.md), so SC1 and every SC2 function are of the base's structure; SC3's
ks_field 1796 -> 1800 is the same figure R0567's record shows (R0569's merge), not R0570's. No Spooky Town row is owed.
