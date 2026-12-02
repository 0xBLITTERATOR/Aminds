R0577 Gate 2 response 1 - the probes run to verify the blind review's claims (2026-12-01, Opus 5.5, the Gate 2 author). Scratch only: /home/francesco/aminds-build/r0577-probe/g2resp/ (outside every work tree); nothing under src/ edited;
nothing built but what the repository's own checks build in their own scratch directories (check_cores_default.sh CD3/CD6, mutate_default_flip.sh's copy); nothing on the board. Heavy runs under flock -x .timing.lock nice -n 19.
  run_checks.sh, run_checks2.sh  the repository's checks on a git clone --shared of the worktree at 50925d2a with the Gate 1 probe's two patches copied in (the revision-1 design): checks_output.txt.
                                 check_smp_barrier.sh also run with the CMake patch alone ('conly'). check_cores_options.sh run on the non-git scratch tree. check_usbh_structure.sh --elf (g) run on the Gate 1 probe's H+U and pair ELFs.
  cfg_probe.sh                   configure-only rows on the revision-1 tree: the default, -DAMINDS_EXT_DRIVES=OFF, -DAMINDS_DISK_MENU=OFF, the M recipe, -DAMINDS_USB_KBD=OFF, W+U, H+U, H+HOST+KBD: cfg_probe_output.txt.
  log_facts.txt                  counts read (grep -a, read-only) from board logs in /home/francesco/projects/Aminds/logs; the logs are not copied.
THE REVISION-2 CMAKE DESIGN, configure-only (tree2 = tree plus rev2_scratch.diff: the term AMINDS_FLIP_CUT in S, R0568-4's forced-wait term):
  cfg_probe_rev2.sh -> cfg_probe_rev2_output.txt: the default is the pair; the M and G recipes compute no USB; W+U is REFUSED by R0568-4's message; H+U and H+HOST+KBD configure; -DAMINDS_USB_HOST=OFF and the no-ROM default compute no USB;
    -DAMINDS_EXT_DRIVES=OFF and -DAMINDS_DISK_MENU=OFF still carry USB (by design, SPEC DS-3.5).
  s_cw_probe.py -> s_cw_probe_output.txt: S's closed world (SPEC DS-3.9) on tree2: 32 inputs, 18 terms, 14 named exemptions, none unclassified, none stale; on the revision-1 tree AMINDS_FLIP_CUT is unclassified (MD2e's catch).
NOT probed here (Gate 3's): R0577's main.c and CMakeLists layer (recut_declared_r0577.sh) and the checks of SPEC section 7 after it; any build of the revision-2 images.
