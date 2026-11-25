R0571 Gate 3 - the mutants (spec 13.11, ADR-0092 D11): the full run at 82235eba (39 run, 38 killed, X19 survived) and X19h at b22f0e75 (survived); X19 argued equivalent in docs/gate3_record.md section 7. The first runs: docs/gate3/mutants_record_run1.md and section 7.
=== mutate_r0571.sh at 82235ebaa049 ===
  X1    KILLED                     T-CFG exit 1     the parser accepts external 4
  X2    KILLED                     T-CFG exit 1     a bad line skipped instead of refusing the file
  X3    KILLED                     T-CFG exit 1     dfK with K > N accepted
  X4    KILLED                     T-CFG exit 1     CR not stripped
  X5    KILLED                     T-BOOT exit 1    the configuration read moved after guest_run_kickstart (here: its call removed from before it)
  X6    KILLED                     T-BOOT exit 1    guest.c composes with a500_pal regardless of the setter
  X7    KILLED                     T-STOR exit 1    the records shared: write_sectors_rec ignores rec
  X8    KILLED                     T-STOR exit 1    a load resets every record
  X9    KILLED                     T-STOR exit 1    identify by exact name instead of cluster
  X10   KILLED                     T-PON exit 1     the power-on check against DF0 dropped
  X11   KILLED                     T-PON exit 1     the check against the lower drives dropped
  X12   KILLED                     T-PON exit 1     the gesture's check dropped (T-SWAP-XD)
  X13   KILLED                     T-PON exit 1     the gesture's refusal without the current restore (T-SWAP-XD)
  X14   KILLED                     T-PON exit 1     one countdown per unit (T-SWAP-XD)
  X15   KILLED                     T-PON exit 1     the tail persists DF0 only (T-W1)
  X16   KILLED                     T-PON exit 1     DF1 published and persisted before DF0 (T-W1)
  X17   KILLED                     HASH10 exit 1    [BM] df1 emitted before the insert's success test
  X18   KILLED                     T-HASH exit 1    board_compare.sh ignores the [XD] profile (replays another)
  X19   SURVIVED                   T-RX exit 0      refexport_xd inserts DF1 after the first step
  X19b  KILLED                     T-RX exit 1      refexport_xd inserts DF1 after many steps (a field and more)
  X20   KILLED                     BOOTIMG exit 1   the .bss bound's XD term dropped (T-BSS)
  X21   KILLED                     T-BOOT exit 1    the SD initialised twice
  X22   KILLED                     T-PON exit 1     an identify failure lets the swap proceed (T-SWAP-XD)
  X23   KILLED                     T-PON exit 1     a DF1 insert writes DF0's current (T-SWAP-XD)
  X24   KILLED                     T-PON exit 1     a DF1 insert writes g_df0_drive (T-SWAP-XD)
  X25   KILLED                     T-PON exit 1     a DF0 busy refusal during DF1's countdown restores DF1's name (T-SWAP-XD)
  X26   KILLED                     T-PON exit 1     a DF1 outcome passed to ks_dm_apply (T-SWAP-XD)
  X27   KILLED                     T-PON exit 1     the power-on loop skipped after a DF0 load failure (C-3 a)
  X28   KILLED                     BOOTIMG exit 1   a second read route to the card
  X28b  KILLED                     BOOTIMG exit 1   a third am_storage_identify call
  X28c  KILLED                     BOOTIMG exit 1   a second am_storage_read_config call
  X29   KILLED                     BOOTIMG exit 1   a _rec write outside ks_card_write_u
  X30   KILLED                     SPELL exit 1     a storage code re-spelled
  X31   KILLED                     T-LIFE exit 1    a scratch am_bus.c without am_bus_init's whole-bus memset
  C1    KILLED                     FATFS exit 1     a third f_read site (the XD view's count)
  C2    KILLED                     MBOX exit 1      a mailbox caller beyond the boot stop
  C3    KILLED                     CCO exit 1       g_swap_unit written outside ks_disk_swap (row 19)
  C4    KILLED                     CD4 exit 1       the XD arm's size assertion re-spelled
  C5    KILLED                     OFFV exit 1      a line outside an AM_EXT_DRIVES arm (spec 1.1)
mutate_r0571: 39 run, 38 killed, 1 not killed
MUT3-DONE rc=1

=== mutate_r0571.sh at b22f0e758418 ===
  X19h  SURVIVED                   T-HASH exit 0    X19's edit judged by T-HASH (the board order)
mutate_r0571: 1 run, 0 killed, 1 not killed
MUT4-DONE rc=1
