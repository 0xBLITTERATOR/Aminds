R0570 GATE 3 - THE SHIPPED IMAGE FROM R0570'S CODE COMMIT, by R0569's recipe (the coordinating session's instruction)

Command, under the lock: bash releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh c856156b <out>. Output, verbatim:

=== build_shipped_r0569.sh (R0569) from c856156b62e8 (a git archive outside every work tree); SOURCE_DATE_EPOCH=1795003200; build directories in /home/francesco/aminds-build/r0570-g3/ev/shipped; aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 ===
  [PASS] the F configuration (flip, cut, cores, disk menu on); name r0569-f; disk=Wb13_1.adf; no board-hash, core0-probe or usb-probe
  [PASS] tools/check_rpi4_boot_image.sh (41 PASS)
  [PASS] the shipped image built twice is cmp-identical (kernel8.img daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a)
  [PASS] the two ELFs are cmp-identical (a84c6bf7c1cd680d71c5646df09233d13352fffd07ba75b9aefd0ab4705287f3)
  [PASS] CONTROL: the r0565-f recipe from c856156b62e8 equals the stacked tree's F image (b01d846d676605e2fe65b6cfbe3cb05a2a9f0bd78d8c7db4a7439527454e90df)
  [PASS] CONTROL: cmp-identical to /home/francesco/aminds-build/stack-s1/build-F/kernel8.img
  [INFO] shipped vs control: sizes 955620 / 955620, differing bytes 1: 952349(71>65) 
  [PASS] shipped vs control: only the image name's digits differ (1 bytes, same size)
SHIPPED r0569-f Wb13_1.adf 955620 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a a84c6bf7c1cd680d71c5646df09233d13352fffd07ba75b9aefd0ab4705287f3
R0569 SHIPPED: ALL CHECKS PASS

READING: R0570's code commit builds the shipped image byte for byte (kernel8-r0569-shipped.img, daf1645b..., twice, reproducible), and
R0569's CONTROL (the r0565-f name) equals the stacked tree's F image. Nothing was written to /home/francesco/aminds-target-images/.
