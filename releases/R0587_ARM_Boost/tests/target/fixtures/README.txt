R0587 fixtures for the --expect-boost selftest (tests/host/check_expect_boost_r0587.py). Added 2026-12-13 at the coordinator's request: the verify must not depend on
untracked, root-owned captures. Each file holds ONLY the "[R0449 KS] t=..." status lines of a real board capture (the project's own text; no ADF or ROM bytes), NUL bytes removed,
CR line ends kept as captured. The IMAGE banner line is not needed by the reader and is not included.

  r0585_f_spooky_status.txt        181 lines  sha256 8ffe38466588d0e204c6d50da2b9e2f861af73f14c48ed8aeb35752c756c3021
      source logs/r0585_f_spooky.log        sha256 ddcbeaf96f4c2b2879ebd124827d3d1715d328d14c83bf9704bc6789233fa41a   (1.5 GHz, the refused-boost shape)
  r0585_f_spooky_boost_status.txt   77 lines  sha256 a433c45abf6a0fc648e6a64238470c7ddeb0a9d62006f9b0aa22bb572890b5ff
      source logs/r0585_f_spooky_boost.log  sha256 7fc125b2f7020f07152b6bc6f05e07b96e26da94a7800c05ce42a24cf7823f09   (1.8 GHz, boost active)

Extraction command (run in the directory holding the two root-owned captures):
  tr -d '\0' < r0585_f_spooky.log       | grep -a '^\[R0449 KS\] t=' > r0585_f_spooky_status.txt
  tr -d '\0' < r0585_f_spooky_boost.log | grep -a '^\[R0449 KS\] t=' > r0585_f_spooky_boost_status.txt
