# R0540 Gate 1 - the prototype (non-normative)

Text only; no binary, no ROM byte. `proto_ref.sh` is the script as run (final form); it was run from the scratchpad against a scratch extract under `.claude/worktrees/r0540-g1/` (git-ignored, 22 MB, **deleted afterwards**). The Kickstart ROM was read in place (`/home/francesco/Amiga_ROM/...`); its sha256 appears in the CMake status line (a public hash, not bytes).

- `proto_ref_result.txt` - the run: extract `40be259d`, both patches by `patch -p1 --fuzz=0`, `diff -r` identity (`rc=0` twice, 11 and 17 files on each side), configure and build of one Reference image (*State of the Art*, name `r0540-bench-r`), a second build in a second fresh directory (**same sha256**), the Reference-era boot-image check (40 PASS, 0 FAIL), and what the HAL prints (from its own source and the image's string table).
- `proto_ref_run1_git_apply_noop.txt` - the **first run**, which applied the patches with `git apply` inside the git-ignored extract: "apply ok" for both and **no change** (the `diff -r` identity fails, `rc=1` twice). Kept as the evidence for ADR-0079 Context 5 (a) and D7.2. The script `proto_ref.sh` is the corrected form (`patch`).
- `boot_check_reference_image.txt` - `tools/check_rpi4_boot_image.sh` of the extract on that image (40 PASS, 0 FAIL).

What the prototype did **not** do: boot anything (the board is Francesco's); build the other five images (the recipe's loop, SPEC section 3); observe a status line (the fields are read from the source and the image's strings, not from a capture: R-REF-LINE).
