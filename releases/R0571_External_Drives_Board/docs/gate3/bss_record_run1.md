R0571 Gate 3 - T-BSS and H1, FIRST RUN at cc9506e0 (FAIL: the XD board-hash image did not compile, ks_xd_tag unused there; fixed in the next commit). Build logs kept outside the repository.
=== bss_hotloop_r0571.sh at cc9506e07658; aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 ===
=== T-BSS ===
  xd: configure exit 0, build exit 0
  [PASS] the XD F image compiles (the 5,099,392-byte assertion holds on the board compiler)
  xd-nocores: configure exit 0, build exit 0
  [PASS] the XD image without the cores compiles (the 1,524,704-byte assertion)
  xd-h: configure exit 0, build exit 2
  [FAIL] the XD board-hash image does not compile
  menu-refused: configure exit 1, build exit 2
  [PASS] AMINDS_EXT_DRIVES=ON with AMINDS_DISK_MENU=ON is refused at configure, the message saying what to type (X1 a)
  [PASS] check_rpi4_boot_image.sh (this commit's) passes on the XD F: [PASS] .bss is 18371264 bytes (g_machine 5099392; bound [5099392, 20196932) ) - the machine instance and the dispatch index are linked
  [PASS] the base's check (today's bound) FAILS on the XD F at its .bss clause: [FAIL] .bss is 18371264 bytes - expected [5099392, 12001904) for a g_machine of 5099392 bytes; is g_machine actually linked?
  [PASS] _stack_top is above __bss_end and inside RAM on the XD F
  [INFO] nm -S of the XD statics: g_swap_unit=0x0000000000000001; g_xd_cfg=0x0000000000000310; g_xd_cfg_buf=0x0000000000001000; g_xd_ident=0x0000000000000010; g_xd_io=0x0000000000532680; g_xd_medium=0x000000000029400c; g_xd_n=0x0000000000000001; g_xd_sd_ok=0x0000000000000004; 
  [INFO] XD F: kernel8.img 971324 B, sha256 b8b609916a0176b3...; __bss_start=0x000000000016d240  __bss_end=0x00000000012f2500  size=18371264 bytes
=== H1 (information only; R0570's hotloop_r0570.sh method; -DAMINDS_DISK_MENU=OFF in both builds) ===
  h1-default: configure exit 0, build exit 0
  h1-default: 00000000000a6880 00000000000000fc T enter_one_cck.lto_priv.0;00000000000a6980 000000000000011c T enter_one_cck.constprop.0;00000000000a6fa0 000000000000023c T am_bus_instruction_boundary.constprop.0;00000000000a6aa0 0000000000000370 T am_bus_cpu_cycle;00000000000a3cc0 0000000000002bbc t enter_one_cck.part.0;
  xd: 00000000000ac280 00000000000000fc T enter_one_cck.lto_priv.0;00000000000ac380 000000000000011c T enter_one_cck.constprop.0;00000000000ac9a0 000000000000023c T am_bus_instruction_boundary.constprop.0;00000000000ac4a0 0000000000000370 T am_bus_cpu_cycle;00000000000a91a0 00000000000030d4 t enter_one_cck.part.0;
  am_bus_cpu_cycle: default 224 lines, XD 224 lines, 82 differing
  am_bus_instruction_boundary.constprop.0: default 147 lines, XD 147 lines, 66 differing
  enter_one_cck.constprop.0: default 75 lines, XD 75 lines, 36 differing
  enter_one_cck.lto_priv.0: default 67 lines, XD 67 lines, 30 differing
  enter_one_cck.part.0: default 2803 lines, XD 3129 lines, 4346 differing
R0571 T-BSS: FAIL
BSS-DONE rc=1
