# R0449 Gate 2: Architecture Review, attempt 2 (blind). ADR-0055 revision 2 and R0449's Gate 1

**Reviewer:** the `gate-architecture-review` subagent, invoked by the R0449
session on 2026-09-10. **Blind:** no expected verdict was given. The scope
set by the invoking session was: (1) check that every attempt-1 finding
is closed, with file:line evidence; (2) review what revision 2 adds; (3)
report any new defect; and answer three named questions (§6).

**Model and effort, stated first (rule 14, §7.2).** This Gate ran on the
subagent's frontmatter default, **Opus**
(`.claude/agents/gate-architecture-review.md:5`, `model: opus`). The model
serving the request identifies itself as `claude-opus-5`. The Machine
Timing design-phase override does not apply here, because that phase
closed on 2026-08-24 (`CLAUDE.md`, the CLOSED section).
`HISTORICAL_BOOT_MILESTONE_STATE.md:53-55` states that this milestone has
no pin. No Fable-to-Opus substitution happened. Effort is **not
observable**: neither `.claude/settings.json` (a `permissions` block only)
nor `~/.claude/settings.json` (keys `agentPushNotifEnabled`, `model`,
`permissions`) has an `effortLevel` key, so this review does not state an
effort level.

**Evidence base, all checked directly rather than taken from the
documents' text:**
- The AHRM node cache (`scratchpad/ahrm_full/`, 760 files). Every sweep
  used `LC_ALL=C /bin/grep -a`, and hyperlinks were extracted from the
  node HTML.
- The code the ADR names, at `main` 546b76d1.
- The research instrument `ks_gated.c` and all four Kickstart run logs.
- The HAL files the release document relies on.

---

## 1. Verdict

**FAIL.** This is a recommendation to Francesco; final approval is his
(Manifest, *Human and AI Collaboration*; Roadmap §3).

Revision 2 is a substantial improvement, and most of what attempt 1 asked
for is now done well:
- The seam is the right one, and its staleness argument holds for every
  observation the guest can make (verified in §6, Q1).
- The configuration statement is where it belongs.
- The ten test cases are the right shape.
- The pre-declared end-to-end criterion was actually measured. The
  measurement is honest: `ks_gated.c` implements D2/D3's rule exactly
  (§3.4), and the logs show what D6 claims.

Two findings block ratification. **Both are defects in the source record,
not in the machine.** Neither changes any line value, the seam, the test
design or the measured GO.

- **B-1 (Family A, with a Family-B consequence).** The Gate 0 sweep lists
  are still incomplete:
  - The original pattern returns 11 nodes, and the record lists 5.
  - The corrected pattern returns 26 nodes. The record names four
    "additions", and two of those four are not returned by the pattern
    at all.
  - Among the nodes never dispositioned is **node01AB**, the Appendix H
    *Device I.D.* node. The hyperlink behind node01AA's RDY- text "ID … See
    below" points **there, not to node0111**.
  - node01AB describes the ID protocol **without** node0111's inversion
    and calls `$0000 0000` **"Reserved"**, not "no drive present".
  - D2 nevertheless calls "no drive present" "the correct and SOURCED
    answer". The ADR also calls node0111 "the 'see below'", following
    attempt 1's own wrong statement of the link.
- **B-2 (§6.4, the standing ruling on citations).** D3's timing sentence
  cites node0110 pin 8 for "hardware's select-to-sense answer is not
  instantaneous". That node gives the setup and hold time of MTRXD*
  around SELxB*. It says nothing about when the sense lines settle. The
  wording came from attempt 1's own m-6. That does not excuse it, and it
  is recorded here so the fault is assigned correctly.

Both fixes are cheap. A re-attempt that applies B-1, B-2 and the
conditions below should be a narrow pass.

---

## 2. What is genuinely new (revision 2's delta over attempt 1's §2)

1. **A machine-configuration statement:** DF0 is present and empty, and
   there are no external drives (D1). This changes the machine's posture
   from ADR-0031's "No drive, no medium" (`docs/adr/0031-disk-dma.md:68`)
   to "a drive, no medium".
2. **The first chipset call on the READ half of the CPU's CIA dispatch,
   and the first wiring from one CIA's pins to the other CIA's inputs.**
   `am_chipset_disk_sense` would read CIA-B's PB3 pin and write CIA-A's
   `port_a_input` bits 2–5 immediately before `am_cia_read`
   (`src/machine/am_memory.c:559-564`). Up to now the read half has
   reached the chipset only for custom registers (`custom_read_word`).
3. **Two public CIA entries.**
   - `am_cia_port_b_pin` is the first public reader of port B's effective
     pin, including node0135's PBON override.
   - `am_cia_port_a_input_bits` is the first production writer of the
     wiring field that ADR-0022 D1 foresaw (`include/aminds/am_cia.h:177-186`).
4. **HAL (release document):**
   - the first guest image embedded from **outside** the tree, behind a
     configure-time sha check;
   - the first wait hook in the PL011 driver, in the shape of
     `am_fb_rpi4_set_wait_hook`;
   - the first image that runs the ROM with no step cap.

**Not new, correctly:**
- no machine state (`sizeof(am_machine_t)` unchanged);
- no change to bus, arbiter or timing;
- no per-CCK work (alternative E2 is rejected on exactly that ground,
  consistent with Francesco's real-time ruling);
- no HAL boundary change under §14.4 (`uart0.c`, the CMake path and
  `guest.c` all stay inside `src/hal/rpi4/`, ADR-0008).

---

## 3. Attempt-1 findings: closure check, one by one

| # | Status | Evidence (file:line in revision 2 unless stated) |
|---|---|---|
| **B-1** (the "driver ignores" clause moved; node0111 never swept) | **CLOSED as scoped by attempt 1.** Its remedy was incomplete; see new B-1. | :44-48 returns "the driver ignores" to the motor-on meaning. Checked verbatim: in node01AA the sentence sits between the motor-on and motor-off sentences. node0111 is cited at :50-55 (quotes checked verbatim, apart from one unmarked truncation, m-13). The ID consequence is at :93-101 and C-DK2 at :317. **However,** attempt 1 (§3 B-1) said node0111 is "the node node01AA's 'See below' points at". The link extracted from `node01AA.html` is `<a href="…node01AB.html">ID</a>`. node0110's "identification mode" is the link that goes to node0111. Attempt 1 was wrong on this point, and revision 2 took the error over (:50). |
| **B-2** (event set not closed) | **CLOSED** | Closure (iii), derive at the point of use (:111-120), with the pin read through the same code as `prb_read`, PBON included (:122-131; `src/machine/am_cia.c:243-257`). Verified that no guest path bypasses it (§6, Q1). Cases 3 (:181-184) and 9 (:198-201) cover the DDRB order and PBON. |
| **B-3** (four drives by bitmask) | **CLOSED** | D1 (:67-78); the "not DF0" row (:87); case 4 (:185-186); alternative (E) (:265-267). |
| **C-1** (name the call site; use public entries) | **CLOSED** | :139-147. The cited lines are correct: dispatch `am_memory.c:559-564`, `am_chipset_custom_strobe` at :632, OVL clause at :642-646. (The signature is not stated: m-6.) |
| **C-2** (alternatives for the seam) | **CLOSED** | E1–E5 at :268-284. Each rejection gives a real reason: E1 an open event set; E2 per-CCK cost; E3 wiring in the chip interface plus an indirect call on every port read; E4 §6.5. |
| **C-3** (full amendment surface) | **CLOSED** | Header :5. The line cites were checked against the ADRs: 0031 :68 / :131-133 / :312-314; 0022 D5's FLAG deferral at `0022-cia-8520-pair.md:246-247`; `am_cia.h:177-186`. The count is corrected ("bits 2–5"). |
| **C-4** (Future implications; Ground truth line) | **CLOSED in form.** The Ground truth line (:6) lacks node01AB, node0114, node01A9 and node00FB; see B-1. | :297-310; :6. |
| **C-5** (the test set) | **PARTIALLY CLOSED** | (ii) ordering, case 3 ✓; (iii) RESET, case 8 ✓ (`am_machine.c:454-457`); (iv) cases 4 and 9 ✓; (v) :148-154 ✓; the structural clause gets its exact grep shape at :206-214 ✓. **(i), the overlay-hazard case, is present but cannot detect a defect in PA0 as written** (see new C-2). |
| **C-6** (pre-declared end-to-end criterion) | **CLOSED** | Outside `verify` (:218-219); observables named (:223-227) and verified against the logs (§3.4); the NO-GO path is stated (:230-231); measured (:234-251). |
| **C-7** (Gate 1 not closed) | **CLOSED as a status.** The content has new defects (C-3 to C-7 below). | Release document :3-11, :35 "Scope (fixed at Gate 1)", :86 "Acceptance (pre-declared at Gate 1)"; H-6 moved to OUT (:83); the model policy decided (:18-21). |
| **C-8** (repair the Gate 0 record) | **NOT CLOSED**; see B-1 | `docs/research_gate0.md:47-66` adds node0110/0111/0112/0135 and records the lesson. The hit list of the corrected sweep is neither shown nor dispositioned. |
| m-1 | CLOSED | :21-23 |
| m-2 | CLOSED | :288-289 |
| m-3 | CLOSED | :87. Verified: CHNG-, WPRO- and TK0- each say "A selected drive"; RDY- says "the selected disk". |
| m-4 | CLOSED | :89-91. `$38` is 0011 1000 (PA2 = 0); `$3C` has all four bits set. |
| m-5 | CLOSED | :316 |
| m-6 | **Applied, but the citation does not support the claim**; see new B-2 | :155-161 |
| m-7 | CLOSED | :232 |

### 3.4 The measured evidence, checked directly

- **`ks_gated.c:42-48` implements D2/D3's rule exactly.**
  - It forms the PB3 pin as `(prb & ddrb) | ~ddrb`. This is `port_read`
    with the input byte at its reset value `$FF` (nothing writes
    `port_b_input`). PBON is correctly left out, because PB3 is not a
    PBON bit.
  - It writes `$38` when DF0 is selected and `$3C` otherwise.
  - It keeps bits 0, 1, 6 and 7 (`& ~0x3C`).
  - It runs before every instruction (`:104`). The only guest-visible
    difference from derive-at-read would be an instruction that writes
    PRB and then reads PRA within the same instruction. This is disclosed
    as "instruction granularity" (:235-236).
- **The logs show what D6 claims.**
  - `ks13_gated_500.log:22` (frame 500): `stopped=0`, `dsk_len=4000`,
    `bplcon0=0302`, `diwstrt=0581`, PC `$FCC1E8` (the flood scanner). GO.
  - `ks13_gated_lineFix_700.log`: frame 400 shows `dmacon=03D0` and
    `color1=000`. Frame 500 meets the same GO. The PNG's colour counts
    add up to 912 × 312 (268,628 + 7,600 + 6,502 + 1,814 = 284,544).
  - The contrast run `ks13_18s.log:22` shows the NO-GO case:
    `stopped=1` at `$FC0F94`, `dsk_len=9CBE`, `prb=77` (DF0 selected,
    motor on). The criterion therefore distinguishes the two outcomes.
- **One observation D6 does not make, and should (m-2).** Every status
  line of the gated run matches the ungated `ks13_nodisk_10s.log` except
  the CIA-A PRA **latch**: `pra=FC` gated against `pra=F8` ungated.
  - A latch whose bit 2 follows the input can only come from a
    read-modify-write of `$BFE001`. So the ROM did read-modify-write PRA
    at a moment when DF0 was **deselected**.
  - This does two things. It is end-to-end evidence that the gating was
    actually active in the run. It also contradicts D6's wording
    "Kickstart selects DF0 before it reads the lines" (:242).

---

## 4. Findings

### BLOCKING

**B-1. The Gate 0 sweeps are still not dispositioned, and a node that
conflicts on a SOURCED-labelled claim was never read (Family A, A-ii; its
consequence falls under Family B, B-ii).**

*Sweep 1: the original pattern.* The record says that
`CHNG|DSKCHANGE|DSKRDY|RDY-|TK0|DSKTRACK0|WPRO|DSKPROT` returns node0117,
014A, 018F, 01AA and 0110 ("All read", `research_gate0.md:40-45`). Run
over the cache, it returns **11** nodes: 00FB, 0110, 0114, 0117, 012E,
014A, 018F, **01A9**, 01AA, **01AB**, 025F. Every one is a genuine text
match.

*Sweep 2: the corrected pattern.* The repair's pattern (`:52`) returns
**26** nodes. The repair lists four "additions" (`:53-63`), and two of
them, node0112 and node0135, do not match the pattern (they were reached
by following links, which is fine but must be stated as such). The other
20 hits have no disposition. Most are off-topic: STRLONG
"identification", chip IDs, parallel DRDY*, autoconfig. Four matter:

- **node01AB, "H External Disk Connector Interface / Device I.D."** This
  is the target of node01AA's RDY- hyperlink ("used as a ID data line.
  See below", where "ID" links to `node01AB.html`). It gives the ID
  procedure: "Convert the 32 values of RDY- into a two 16-bit word", with
  **no inversion instruction**. Its table reads "0000 … 0000 **Reserved**
  ($0000 0000)" and "1111 … 1111 Amiga standard 3.25 ($FFFF FFFF)".
  node0111 instead says "$0000 0000 - no drive present" and "The serial
  input data is active low and must therefore be inverted to be
  consistent with the above table."
  - The two nodes disagree on what `$0000 0000` means.
  - node01AB is silent on the inversion. Read literally, raw all-ones
    from an absent unit would decode as "Amiga standard 3.25", the
    opposite answer.
  - D2 (:93-97) calls "no drive present" "the correct and SOURCED
    answer", and C-DK2 (:317) repeats it, without weighing node01AB. The
    protocol's B-ii requires the record to say why the winning source is
    more authoritative on the point in dispute.
  - node0111 can win on the inversion: it is the only node that states
    one, and node01AB is an abstention on that point (B-iii). But the
    record has to say so. The label conflict ("no drive present" against
    "Reserved") has to be recorded, for example as a SRC row with no
    model impact.
- **node0114, "E / Internal Connectors / Internal Disk" (J10).** The
  internal drive's own connector: `SEL0B*` pin 10, `CHNG*` 2, `TK0*` 26,
  `WPRO*` 28, **`RDY*` 34**, and a drive-0 motor line `MTR0D*` (pins 4 and
  16) instead of MTRXD*. This node is the corpus basis for D1's "DF0
  present". It also bears directly on C-DK2: the internal drive's RDY* is
  wired, and its motor signal is not the MTRXD*/SELxB* flip-flop that
  node0111/node01AB's ID initialisation drives. The question C-DK2 leaves
  open therefore has corpus context that the row should cite.
- **node01A9, "H / Summary Table".** The sense pins 1, 11, 14 and 15 are
  class "I/O: input in driver, but bidirectional input (**1k pullup**)".
  This is the direct source for D2's "not DF0" row, which currently
  relies on an inference from what node0112 point 3 does not list, plus
  the CIA's passive pull-ups.
- **node00FB, "E / Amiga I/O Connector Pins / External Disk".** "SEL1B*
  is not drive 1, but rather the first external drive. Not all select
  lines may be implemented." This supports D1's "no external drives".

The misattribution inside B-1. The ADR's "node0111 (the 'see below')"
(:50) follows its quotation of node01AA's RDY- text, which ends "See
below." The ADR's quotation of node0110 pin 1 stops before node0110's own
"See below". So the only "see below" on the ADR's page is node01AA's, and
it points at node01AB, not node0111. Under Francesco's ruling of
2026-09-06 a citation that points at the wrong document is blocking
whatever its weight. That applies here, and the error originated in
attempt 1's review.

*Remedy (none of it changes a model value):*
1. Show both sweeps' complete hit lists with a one-line disposition for
   every node.
2. Cite node01AB, and resolve or record its conflict with node0111 under
   B-ii.
3. Correct the "see below" attribution: node01AA links to node01AB,
   node0110 links to node0111.
4. Use node0114 in D1 and C-DK2, node01A9 in D2's "not DF0" row, and
   node00FB in D1.
5. Update the Ground truth line (:6) and the release document's list
   (:21-24).
6. Record the lesson in the protocol's own terms: an A-ii failure that
   the repair repeated. Two consecutive records listed hits from memory
   instead of from the sweep's output.

**B-2. The timing citation does not support its claim (§6.4; blocking
under the 2026-09-06 ruling).**

D3 (:155-157) says: "hardware's select-to-sense answer is not
instantaneous (node0110 pin 8: 1.4 µs setup/hold of MTRXD* around
SELxB*)". node0110 pin 8 reads, verbatim: "Motor on data, clocked into
drive's motor-on flip-flop by the active transition of SELxB*. Guaranteed
setup time is 1.4 usec. Guaranteed hold time is 1.4 usec."

That is a constraint on how the **system** drives the motor line around a
select edge. It says nothing about when a drive's **sense outputs**
become valid after a select. No node in the cache gives a select-to-sense
settling time, and the "settling time" in :160-161 has no source.

The sentence originated in attempt 1's m-6, which cited node01AA's
identical 1.4 µs text for it. The reviewer introduced this error, and it
is recorded here as such.

*Remedy, one sentence:* "The corpus gives no select-to-sense settling
time. The only timing it gives around a select edge is node0110 pin 8's
1.4 µs MTRXD* setup and hold, a constraint on the system, not on the
drive's outputs. The model answers at the ESYNC anchor of the PRA read,
which ADR-0024 D4 places at least one E period after the PRB write's own
anchor."

### CONDITIONS

**C-1. The stored value and a public entry's contract.** This is the
staleness answer of §6, Q1, stated as a requirement.

D3 says "there is no stored answer to go stale" (:115-118). Its own state
bullet (:149-151) says bits 2–5 "hold the lines as of the last CIA-A PRA
read". The second statement is the accurate one: the value **is** stored,
and it is refreshed before every observation the guest can make.

The public `am_cia_port_a_pin` promises "the DDR-gated effective level of
port A bit `bit`" (`include/aminds/am_cia.h:214-222`). For CIA-A bits 2–5
that promise becomes "as of the last PRA read". There is no such caller
today: the only production callers pass bit 0 (`am_memory.c:645`,
`am_machine.c:457`), and nothing under `src/hal` reads `cia_a`. But the
drive layer, a diagnostic, or a debugger would be the first.

*Required:*
1. Correct the wording at :115-118.
2. Annotate `am_cia_port_a_pin`'s header comment in the same pass as
   `am_cia.h:177-186`: CIA-A bits 2–5 are valid only as observed through
   a PRA read.
3. Name the rule for readers outside the model: call
   `am_chipset_disk_sense` first, the shape of ADR-0054 D4's
   `am_chipset_denise_sync`. Alternatively, extend the structural clause
   so that no `src/` caller passes `am_cia_port_a_pin(…cia_a…, 2..5)`.

**C-2. As specified, the overlay-hazard test cannot detect a defect in
PA0.**

Case 6 (:188-192) runs with DDRA = `$03`. PA0 is then an output, so
`am_cia_port_a_pin(cia_a, 0)` returns the **latch**, whatever
`port_a_input` holds (`am_cia.c:406`). The test lists PA1, PA6 and PA7 for
the field check but not PA0. A caller mask that also clears bit 0 (for
example `$3D`) passes cases 6 and 10 alike: case 10 exercises the entry
with the test's own mask, not the chipset's. The dangerous state is the
reset state, DDRA bit 0 an input and the overlay asserted. There, a
cleared bit 0 drops the ROM at the next PRA or DDRA write, through the
re-derivation at `am_memory.c:642-646`.

*Required:*
- add a DDRA = `$00` variant: select DF0, read PRA, then write DDRA =
  `$00` so that the re-derivation runs. The overlay must still be
  asserted and `port_a_input` bit 0 must still be 1;
- include PA0 in case 6's field assertions;
- or pin the literal `0x3C` at the one call site in the structural clause.

**C-3. Acceptance 3 cannot be met as written.** "WITHOUT the ROM
variable: `kernel8.img` byte-identical to main's" (release document
:96-98, and :55-56 in scope item 2). The shipped image links the model
sources (`src/hal/rpi4/CMakeLists.txt:118-138`), so ADR-0055's change to
`am_memory.c`, `am_cia.c` and `am_chipset.c` alters the image, and so
does the `uart0.c` hook. A pre-declared criterion that fails by
construction invites a silent reinterpretation at Gate 4, which the
condition-trigger discipline forbids.

*Required:* restate it before Gate 3. For example: with the variable
unset,
- the image contains no Kickstart stage and no ROM bytes (`nm`: no
  `k_kickstart_rom` and no `guest_run_kickstart`; the size in the expected
  range);
- every existing target stage is unchanged in behaviour;
- the image differs from main's only through ADR-0055's model change and
  the UART hook, each named.

Also run the cross `verify` (`tools/check_rpi4_boot_image.sh`, including
its 1 MiB image ceiling at `:44-51`) on the Kickstart image. About 516 KB
plus 256 KB fits, but nothing says the check is run.

**C-4. The UART wait hook: in scope, but its acceptance cannot tell pass
from fail and its register disposition is imprecise** (§6, Q3).

- Acceptance 7, "No audible artefact while the Kickstart stage prints"
  (:116), is judged by ear on a guest that makes no sound. At every
  25-frame snapshot of both host runs, DMACON is `0000/0200/02D0/03D0/03F0`:
  AUD0–3EN are never set. A gap in the FIFO on a constant signal cannot
  be heard. The register row itself names the correct instrument
  ("GAPO … is NOT the instrument … `fifo_empty_drains` is",
  `HISTORICAL_BOOT_MILESTONE_STATE.md:218`). *Required:* acceptance 7
  becomes `fifo_empty_drains` = 0 (and `max_drain_gap_us` below 144 µs,
  if printed) over a stretch of the Kickstart stage that includes status
  lines.
- "Inside the R0447 rule" (:70) is inaccurate. R0447 shipped "no UART
  inside a paced audio run" (`CUSTOM_CHIPSET_MILESTONE_STATE.md:952`).
  This release replaces that practice for its own stage with the other
  half of the rule. The quoted wording "the drain runs in every wait the
  HAL owns" (:78-79) comes from the polled-delivery residual row, not
  from C-AO-R1's row, which says "every core wait feeds the FIFO". The
  substance is ratified in C-AO-R1's companion rules. *Required:* say
  that the practice is replaced, and quote the right row.
- Gate 5's "the polled-delivery residual's UART clause discharged"
  (:128-129) needs to be stated precisely. That row's trigger ("the first
  stage … that adds a core wait") **fires with this release**. Record the
  firing and its disposition: the UART TX wait is now fed. The row stays
  open, with its owner unchanged (DMA delivery, its own ADR), for waits
  the HAL does not own and for the cost of polling.
- State the hook's invariant, which the mailbox precedent never had to:
  **the drain callback must never print.** `am_audio_rpi4_drain` does not
  print today; a print inside it would recurse.
- Classify it explicitly as Platform Output behaviour (Francesco's
  ADR-0046 classification rule).

**C-5. Scope item 4(c), the Paula TXD decoder, has no acceptance
criterion, and the objective does not need it.**

No criterion from 1 to 7 mentions TXD. A per-step sampler is extra work
in the paced loop of a release whose acceptance 5 requires pacing at
1.00×. Under §6.5: either drop it and leave G8 with its owner, or state
why R0449 needs it and give it a criterion and a cost statement.

**C-6. "Milestone rule 1 by construction" is claimed but not built.**

`.gitignore` would gain `kickstart_image.h` (:54-55). The linked
`aminds_rpi4_boot.elf` and `kernel8.img`, both of which contain the ROM,
are ignored only if the build directory happens to be on the ignore
list. The list has `build/`, `build-rpi4/`, `build-rpi4-pmu/` and a few
others; it has no `*.img` and no `*.elf`, and the release document names
no build directory. The worktree already has ad-hoc directories such as
`build-chk-with/` and `build-rpi4-merged/` holding `kernel8.img`, and
none of them is on the list.

*Required:* name the Kickstart build directory and ignore it. Or refuse,
at configure time, when `CMAKE_BINARY_DIR` is inside the source tree and
not ignored (`git check-ignore`). Or ignore `kernel8*.img` and `*.elf`.

Also name the generator. `tools/embed_guest.py` hard-codes the guest's
name, comment and symbol (`:14-38`), so the release has three choices: a
new script, a change to that script, or CMake's own `file(READ … HEX)`.
If `python3` becomes a dependency of the cross configure, say so.

**C-7. The label text drawn upside down: carry it, and state what
acceptance 6 can and cannot settle.**

In the host frame (`tests/host/ks13_gated_lineFix_fr700_hand.png`) the
disk label ("AMIGA Workbench") is rotated by 180°, while "V1.3" beside it
is upright. The ADR correctly reaches no conclusion (:249-251). But it
passes the question to "Francesco's scrutiny of the target capture". The
target runs the same model, so its frame will reproduce the host frame.
Acceptance 6 ("scrutinised … pixel-wise against the host frame",
:111-113) therefore checks the Platform Output path, not the image's
historical correctness. A clean match must not be read as settling the
label.

*Required:*
- register the observation with an owner and a concrete trigger. R0450's
  Gate 2 is the natural owner: its Gate 0 evidence has the ROM's blit
  programs, and a rotated stroke pattern is the kind of thing a LINE
  octant decoding would produce. That is a question to check, not a
  claim. The other trigger is hardware evidence Francesco chooses to
  admit;
- say in acceptance 6 what a match proves.

### MINOR

- **m-1** D2's PA5 motor-on row (:86) and alternative (D) (:262-264)
  cite node01AA. node018F PA5's first sentence, "The drive will pull this
  line low when the motor is known to be rotating at full speed", does
  not mention the disk. It is an abstention on the empty-drive case
  (B-iii), so record it as consulted. The value stands.
- **m-2** D6 (:242): replace "Kickstart selects DF0 before it reads the
  lines" with the evidence. The gated and ungated runs match at every
  status line except the PRA latch (`FC` against `F8`), which a
  read-modify-write of PRA with DF0 deselected produced. So no
  control-flow decision in 500 frames depended on PA2–PA5 read with DF0
  deselected; the rest is HYPOTHESIS. Optionally add `pra=FC` to GO as the
  end-to-end sign that the gating is active.
- **m-3** D6 has two consecutive "NO-GO" lines (:227-231). Merge them.
- **m-4** "the twelve `machine_state_equal` memcmps" (:152) is ADR-0031's
  count at that time; 18 test files use it today. Drop the number or
  recount. `CMakeLists.txt:3058-3063` registers the blitter and Denise
  checks; `check_bus_discipline.sh` is at `:3102`.
- **m-5** The scope of the structural clause: D3 says "ONLY caller … in
  `src/`" (:147), while D5 sweeps `src/machine/*.c` (:209). Sweep all of
  `src/`: the HAL includes `am_cia.h`, and a future fire-button driver
  would write PA6/PA7.
- **m-6** State `am_chipset_disk_sense`'s signature and, in the house
  style of `am_memory.c:540-551`, the structural argument for discarding
  its status at the call site.
- **m-7** D1 is correctly separated as Francesco's decision (§6, Q2). Per
  the explain-ratifications rule, gather its alternatives in D1:
  - (i) DF0 present and empty, the one chosen;
  - (ii) no drive at all. This is ADR-0031's literal posture, faithful to
    a machine without a drive, which is not the reference A500 whose
    internal connector node0114 documents; the boot stalls, measured;
  - (iii) DF0 plus an external drive, which is out of scope because the
    ID answer needs the drive layer.

  Alternative (B)'s stated reason, "asserts a diskette that does not
  exist" (:257-259), assumes D1 and should be rephrased as (ii).
- **m-8** D1's "exactly what a drive with no diskette delivers" (:76-77):
  cite ADR-0031 D2's ratified wording ("faithful: no medium, no data").
  Whether a present, empty drive delivers words to a non-sync read is not
  in the corpus. Name it in D4 as a question for the drive layer.
- **m-9** Standing register rule (rows in the same pass that creates the
  item): add C-DK1, C-DK2 and D1's row to `HISTORICAL_BOOT_MILESTONE_STATE.md`
  now, marked PROPOSED, instead of "at Gate 5" (:312).
- **m-10** Gate plan: add the Gate 5 clean ADR text and
  `docs/adr_history.md` step (standing rule; revision 2 carries inline
  "B-n/C-n" markers). For the target session, state how many sessions it
  costs and the order of the run sheet (scarcest-resource rule).
- **m-11** Acceptance 2: the unmodified instrument prints status every 25
  frames and dumps only the first and last frames. It cannot observe
  "frame ≈ 394". Name what it can observe: `dmacon=03D0`, `color1=000` at
  frame 400, and the last-frame PPM.
- **m-12** The acceptance 3 step "a copy with one byte changed, made and
  deleted in the scratchpad": the scratchpad contains the worktree, so
  put the copy outside any worktree and say where.
- **m-13** Unmarked truncations inside quotation marks:
  - node0111 "…must therefore be inverted." continues "…to be consistent
    with the above table";
  - node0112 "…may support fewer." continues "…fewer external devices".

  Mark the elisions.

---

## 5. §7.3, the boundaries, and whether an ADR is needed (delta over attempt 1 §§4–6)

**§7.3 priority order.**
- **Historical Fidelity:** the line values are unchanged and correct.
  B-1 concerns the *meaning* D2 gives to the ID protocol, not a level.
- **Architectural Correctness:** the seam is sound. C-1 is a contract
  gap, not a flaw in the design.
- **Maintainability:** good: one function, two entries, one call site,
  one clause.
- **Reproducibility:** unchanged, because identical trajectories perform
  identical reads.
- **Performance:** one compare per CIA read and nothing per CCK. The TXD
  sampler (C-5) is the only new per-step cost in the release, and it has
  not been assessed.
- **Development Convenience:** decides nothing.

**Boundaries.**
- **§14.2 layers:** respected. Memory calls the chipset, which calls the
  CIAs, on the licensed direction of `am_chipset_custom_strobe`.
- **§14.3 no leakage:** not touched.
- **§14.4 HAL:** not touched; everything HAL-side stays inside
  `src/hal/rpi4/`.
- **§15.6 state ownership:** respected. The CIA owns the field; the level
  is written only through the CIA's entry. C-1 closes the gap at the
  reader.
- **§16.2 isolation:** `test_cia_core` is untouched.
- **§16.3 no hidden coupling:** the coupling from CIA-B to CIA-A is
  explicit (one named function, one named caller, a structural clause).
  C-1 and m-5 complete it.

**ADR need.** Yes, ADR-0055 stays a separate ADR (attempt 1 §6 still
holds).

The HAL items **correctly get no ADR**. The ROM path is a HAL build
decision under ADR-0008 with no hardware fact in it. The UART hook
applies C-AO-R1's ratified companion rule, in the shape of R0447's
mailbox hook, which R0447's Gate 1 also shipped without an ADR. Both
should be recorded as Platform Output conventions (C-4).

**Gate 3 model.** I agree: Opus, `gate-new-mechanism-implementation`.
Nothing here needs Fable. B-1 is a matter of reading nodes already in the
cache.

---

## 6. The three questions, answered

**Q1. Is "derive at the PRA read" free of staleness for every
guest-visible observation of PA2–PA5? Yes.** Each path was checked:

- **All CPU accesses to a CIA** go through `cia_for_cycle`. It is called
  only from `timed_byte_read` (`am_memory.c:560`) and `timed_byte_write`
  (`:637`). Word and long reads are built from `timed_byte_read`
  (`:708-709`). The untimed path reaches no device.
- **No DMA engine and not the Copper** reads a CIA.
- **Inside the CIA,** `port_a_input` is read only by `port_read` for the
  PRA read (`am_cia.c:431`) and by `am_cia_port_a_pin` (`:406`).
- **No ICR source derives from PA pins.** CIA-A's FLAG is the Centronics
  ack* (ADR-0022 D5, `:246-247`).
- **Read-modify-write instructions** read through the same path. They
  write the derived bits into the latch, which is the 8520's documented
  behaviour (node0131), and the logs show exactly that effect (`FC`
  against `F8`).
- **RESET** re-initialises the CIAs, and the next read derives again.

The value stored between reads matters only to observers outside the
guest:
- `am_cia_port_a_pin` for bits 2–5 (no caller today; C-1);
- instruments that read the field (the research tools write it and never
  read it to make a decision);
- whole-machine memcmps, where it is deterministic.

**Q2. Is D1 correctly separated as Francesco's decision? Yes.**
- It is labelled as his (:67-74, header :3).
- It has its own register row with him as owner (:318).
- It is named in the release document's ratification line (:123-124).

Two improvements:
- gather the configuration alternatives in D1 (m-7);
- give D1 its corpus basis, node0114 for the internal drive and node00FB
  / node0112 for the absent external drives. This is folded into B-1.

**Q3. Is the scope minimal (§6.5)? Is the UART wait hook in scope?**
- **The model side** is minimal.
- **The UART hook is in scope.**
  - The release itself creates the wait (status lines printed while the
    Kickstart stage's audio sink is live).
  - C-AO-R1's ratified companion rule requires every core wait under
    polled delivery to feed the FIFO.
  - It is HAL-internal, and it copies an existing mechanism in the same
    shape (`am_fb_rpi4.c:115-146`).
  - Splitting it off would leave R0449 either breaking that rule or
    without its own Gate 4 diagnostics.

  Its acceptance and its register disposition must be fixed (C-4).
- **The TXD decoder is not justified** (C-5).
- **Compiling the R-PO stages out of the Kickstart image** is fine.

---

## 7. What a re-attempt must contain

1. **B-1:**
   - complete hit lists for both sweeps, with a disposition per node;
   - node01AB cited, and its conflict with node0111 resolved under B-ii or
     recorded as a SRC row;
   - the "see below" attribution corrected (node01AA leads to node01AB,
     node0110 to node0111);
   - node0114, node01A9 and node00FB used in D1, D2 and C-DK2;
   - the Ground truth lines updated in the ADR and the release document.
2. **B-2:** the timing sentence rewritten so that it claims only what
   node0110 pin 8 states.
3. **C-1 to C-7 applied.** C-3, C-4, C-5 and C-6 are edits to the release
   document (Gate 1). C-7 needs a register row and an owner.
4. The minor findings folded in.

None of this changes a line value, the derive-at-read seam, the ten-case
test design, or the measured GO.

---

**Gate 2 verdict (attempt 2): FAIL.** This is a recommendation for
Francesco's approval, not a completed gate pass. Re-attempt once B-1 and
B-2 are applied. The conditions can go into the same revision and be
re-checked in the same pass.
