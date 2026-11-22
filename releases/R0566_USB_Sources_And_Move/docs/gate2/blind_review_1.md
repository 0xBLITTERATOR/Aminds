# R0566: blind Gate 2 Architecture Review, attempt 1

## Review conditions

- **Reviewer:** subagent `gate-architecture-review` on Opus 5.5, effort `high`.
- **Input:** `r0566-gate0` at `b39f2562`, read only.
- **Method:** the independent checks ran on a `git archive` export. The base tree and the base with the move applied were each simulated.
- **Record:** the coordinating session committed this record from the reviewer's final message.

## Recommendation: BLOCKED

The design is sound. But as written, the spec cannot pass its own AT-8, nor AT-2 for the H image, and one ADR-0088 citation does not carry its claim. All three fixes are text edits, so a narrow re-review of revision 2 is enough.

## What is genuinely new

- A second producer of the D4 packet: variant D, under the name "virtual keyboard MCU".
- A portable HAL unit set shared by two build systems. This is the first time the RP2040 build compiles sources from `src/`. It also adds a new `tests/hal/` folder.
- A source ruling for host-platform USB, PCIe and vendor documents.
- There is no new CPU or machine state, and no change to the Reference or the Oracle.

**Boundaries.** §14.2, §14.3, §14.4 with ADR-0008, §16.2 and §16.3 are respected, with the exception of B-1, which is a hidden coupling of the kind §16.3 is about.

**ADRs.** No ADR beyond A2 and ADR-0088 is needed. ADR-0088's form is consistent with ADR-0060 and ADR-0073.

## BLOCKING

### B-1. The full verify fails after the move (AT-8)

- `tests/check_audio_lazy_structure.sh:361`, row (d), lists every `memset` and `memcpy` in `src/` and `tools/`, and fails on any new hit.
- After the move, `src/hal/usbhid/am_keymap.c` adds `am_keymap_build 1` and `am_keymap_validate 1`.
- Simulated: the base tree gives PASS and the moved tree gives FAIL.
- Every other directory-sweeping check in verify was run on both trees. Only (d) fails.
- **Rule 3:** R0561 (held) edits the same list. R0561's `check_cia_lazy_structure.sh` (d) carries the same list. So R0566's region is no longer disjoint from R0561's.

**Fix:**
1. Add the two rows with their disposition and update the `expect` count, amended where it lives.
2. Add the file to §2.6 and P-3 (b).
3. Restate Gate 0 §4 to say the regions overlap: the release that integrates second re-amends, and R0561's rebase owes rows in both lists.
4. Add a Gate 3 step that names every verify check sweeping `src/` by directory.

### B-2. The H image cannot be cmp-identical under same-clone builds

- With `AMINDS_BOARD_HASH=ON`, the image embeds `AM_BUILD_ID` from `git rev-parse HEAD`, plus `-dirty` (`tools/build_identity.cmake:19-33`; `src/hal/rpi4/CMakeLists.txt:1015-1029`; `main.c:3520`).
- Spec §4 checks out B and R in one clone, so the two H images carry different commits.
- The precedent (R0539, R0541 and R0543, `offbuild_identity.sh:4-5`) avoids this.

**Fix:** extract B, then R, by `git archive` into the same fixed path outside every repository.

### B-3. ADR-0088 S7's citation does not carry its claim (§6.4)

- `adr_0088_draft.md:112` says "a later revision needs no new ruling (ADR-0073 Addendum A2's precedent)". But ADR-0073 A2 (`0073:210-212`) was "Decided by Francesco on 2026-10-09", which is the opposite.
- S1's "Revision 1.0 … does not need asking" (`:47`) pre-admits a source that 3a did not name.

**Fix:** drop both clauses, or list them as the session's own proposals.

## CONDITIONS

**C-1.** A2.2 (3)'s list misses duties that live in the RP2040 glue:
- A1.2 (13), the `DEV_STATUS` repeat;
- A1.2 (16), the 8 ms floor;
- `DEV_STATUS` at mount and unmount;
- `STATUS` at bring-up;
- the Competition Pro driver.

These are in `firmware/rp2040/src/main.c:96-124`, `:156-246`, `:215`, `:336` and `:447-470`.

**Fix:**
- State that these are the virtual keyboard MCU's duties, realised by the glue.
- Name A1.2 (13) and (16) in A2.4.
- Re-sweep with "firmware" and "UART".

**C-2.** Lines in ADR-0034 that the sweep missed:
- `0034:281-282`;
- `:279`, to be named for P4;
- `:509-511`, the "two codebases" sentence.

Also state whether A2.2 (4) covers D4's heading.

**C-3.** A2.4 and D's description pre-state P2-P4 shapes: the ring, the drain call sites, the mailbox call, and the MMIO rules. Label that column as the Roadmap's plan, binding nothing, or reduce it to names.

**C-4.** The mailbox wiki's admission rests on Roadmap v2.3 §9B `:411`, not on Q3 3c.
- Cite `:411` on S3's wiki row.
- `ratifica.md:18-22` must name the wiki and any session additions.

**C-5.** `sources_r0566.md:153-158` is false. Four package files are on chapter 9 or 11 subjects:
- the LPM ECN `9774dc93…`;
- the LPM errata `824c06e7…`;
- the IAD ECN `49423925…`;
- the TEST_MODE ECN `12fe237a…`.

**Fix:**
- Correct it with a dated note.
- Record them as owed before P3's Gate 2 in S1's USB 2.0 row.
- R-USB-SRC closes with that residual moved to P3.

**C-6.** M6 does not sweep `src/hal/*.c`, and it matches includes by bare name only. M3 passes unparsed `#include` lines.

**Fix:**
- Extend M6 (b) to `src/hal/*.{c,h}`, matching on the basename and on any `usbhid` component.
- Add a mutant.
- Make M3 fail on any unparsed include.

**C-7.** MU7 removes `am_hostmap.c`'s line, which exists only under D4 a. Target `am_keymap.c` instead.

**C-8.** P-2 (b)'s precondition must also diff `include/aminds/am_packet.h`.

## NOTES

- **N-1.** `risposte.md:25`: D1 a is clause A2.3, not A2.7.
- **N-2.** These scripts name the old paths:
  - `docs/research/osd_hal/citations.sh`;
  - `unmapped_hid_keys.py`;
  - R0564's `citations.sh` and `verify_citations_gate1.sh`.

  Disposition them as history.
- **N-3.** D3 (a) is sound. Write it as a pointer only.
- **N-4.** D4 (a) is sound. Both modules compile freestanding under `aarch64-none-elf-gcc` 15.2 and under the host `cc`.
- **N-5.** Keep the `am_disk_menu.h:61` comment.
- **N-6.** P-1's three configurations are enough.
- **N-7.** In S2, add "independence not presumed" (`GATE0_RESEARCH_PROTOCOL.md:214-216`) for the tag and the VL805 quirks.
- **N-8.** Release Document `:7`: Opus at Gate 4 comes from rule 13, not Q10 a.
- **N-9.** Annotate `0034:121` ("B is the only candidate…") as true of A-C only.

## Checks that passed

- Every hash in ADR-0088 S1, S3 and S6 matches its local file.
- The Circle, U-Boot and Linux clones are at their pins.
- The spot-checked line citations carry their claims.
- HUT: 90 of 90 pairs.
- The file list is complete: 24 files.
- The RP2040 proof is sound: there is no `__FILE__` or `assert`, no header collision, the link order is kept, and only allocated sections reach the `.bin` and `.uf2`.
- The Pi proof is sound apart from B-2.

## Not verified

- No image was built. Full verify, the mutation scripts and the C tests were not run.
- Six history-dependent checks failed identically on both trees because the export has no git history.
- The `rpi-6.12.y` pin `dcc3a57b`: the local copy is not a git repository.
- xHCI §5.2 and the Intel Type 1 pages: hashes only.
- The four ECNs were identified by their section numbers only.
