R0577 Gate 0 host probe (2026-12-01): is the pair "USB image + external drives" buildable, and does it keep the shipped tick's structure?
Run on the PC, scratch directory outside every work tree, from a git archive of main 68bfb0a5. Nothing on the board; no board result is claimed.
pair_probe.sh builds (a) F = the shipped configuration (reproduces kernel8-r0575-shipped.img, sha 854bb47b...) and (b) F + AMINDS_USB_HOST/KBD/PTR/PAD + AMINDS_EXT_DRIVES=ON,
with refusal R0572-1 removed in the SCRATCH copy of src/hal/rpi4/CMakeLists.txt only (the tree is not edited), then runs R0563's check_cck_structure.sh strictly (a against b),
check_usb_worker.sh and check_rpi4_boot_image.sh on b. pair_probe_output.txt is the output (paths shortened), with the hand-appended sizes and the board-hash refusal.
The script's W and REPO variables name this session's scratch paths; to re-run, point REPO at a tree holding main 68bfb0a5 and W at an empty directory outside every work tree.
