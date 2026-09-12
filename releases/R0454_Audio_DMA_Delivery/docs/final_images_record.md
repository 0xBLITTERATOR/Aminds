# R0454 — the final images' record (2026-09-11)

Companion to `gate3_addendum_a2.md`, which lives on `release/r0454-audio-dma-delivery`.

## The final images (2026-09-11)

| image | configuration | size | sha256 | cross check |
|---|---|---|---|---|
| `kernel8-r0454a2-ks.img` | the Kickstart ROM read in place, from a build directory outside every git work tree (CMake: "allowed"; ROM 262,144 B, `ee05862d…13ca53`) | 799,032 B | `23b4a301a81ad709320d5bac6235242c4357bc26ad320f1ae1b89e6d26fcf6d9` | 20 PASS, 0 FAIL |
| `kernel8-r0454a2-rpo.img` | default, no ROM | 543,528 B | `226da9e524cd9af4852389791422cc7ad1a5e7bcfbcd621d1df6fbd38626509b` | 20 PASS, 0 FAIL |

- **Source:** `main` `bb8b8b74` → R0449 `e263ef84` → R0458 `3a1d9a7a` →
  R0454 `cfc7e36e`. The scratch merge commit is `378ef6e3`, never pushed.
- **Resolutions:** the textual ones per `gate3_notes.md`, and the
  Kickstart integration in the A2 form above.
- **The diff against `main`** (`main.c`, `guest.c`, the check script) is
  `final_images_source_2026-09-11.patch`, with no ROM content.
- **Builds:** only the four known warnings, in both.
- **Host `verify` on the merged tree:** exit 0, 0 `[FAIL]`. The chain unit reads 1,213 checks, MCL68 reaches `ALL_DONE` at 1,611,724, and `test_copper` passes group 3b.

The run sheet is `../tests/target/session_run_sheet_final.md`.
