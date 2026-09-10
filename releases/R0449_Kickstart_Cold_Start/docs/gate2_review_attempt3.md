# R0449 Gate 2: Architecture Review, attempt 3 (blind). ADR-0055 revision 3 and R0449's Gate 1

**Reviewer:** the `gate-architecture-review` subagent, invoked by the R0449
session on 2026-09-10. **Blind:** no expected verdict was given. **Scope,
as set by the invoking session (closure-scoped):** (1) verify, finding by
finding and with file:line evidence, that every attempt-2 finding (B-1,
B-2, C-1…C-7, m-1…m-13) is closed; (2) check what revision 3 adds:
- the two sweep tables, re-run here;
- the SRC-DK1 weighing of node01AB against node0111;
- the new host evidence (`ks_prb.c`, `ks13_gated_prb_450.log`) and the
  labelling of what the ADR infers from it;
- the D1 configuration alternatives;
- the release document's acceptance 3, 6 and 7, the C-6
  build-directory design with its configure-time refusal and
  `.gitignore`, the CMake-native embedding, and the one-session run
  sheet.

Genuinely closed findings are not re-opened.

**Model and effort, stated first (rule 14, §7.2).**
- **Model:** this Gate ran on the subagent's frontmatter default, **Opus**
  (`.claude/agents/gate-architecture-review.md:5`, `model: opus`). The
  serving model identifies itself as `claude-opus-5`.
- **No override applies:** the Machine Timing design-phase override
  closed on 2026-08-24 (`CLAUDE.md`, the CLOSED section), and
  `HISTORICAL_BOOT_MILESTONE_STATE.md:53-55` gives this milestone no
  pin. No Fable-to-Opus substitution happened.
- **Effort is not observable.** `grep effortLevel` over
  `.claude/settings.json` and `~/.claude/settings.json` finds nothing
  (exit 1), so this review states no effort level.

**Revisions reviewed.** The ADR, the release document and the Gate 0
record were reviewed at `main` c613583d, the revision-3 commit. During the
review the worktree moved to 0cce6dd1. That commit changes only the state
file's rotated-label row (it narrows the row to "already in the
ROM-drawn bitmap") and does not touch anything reviewed here.

**Evidence base, all checked directly:**
- the AHRM cache (`scratchpad/ahrm_full/`: 746 HTML nodes; 760 files in
  all, including 8 GIFs and the index text files). Every content sweep
  used `LC_ALL=C /bin/grep -a`, and hyperlinks were extracted from the
  node HTML;
- the research instrument `ks_prb.c` and its log, re-counted with a
  script;
- the code, ADR and HAL lines the documents cite;
- the CMake-native embedding, tried out in a throwaway scratch
  directory with a random 256 KB file (never the ROM).

---

## 1. Verdict

**PASS WITH CONDITIONS.** This is a recommendation to Francesco. Final
approval of ADR-0055 (including D1's configuration statement) and of
R0449's Gate 1 is his.

**Every attempt-2 finding is closed** (§3):
- **B-1:** the sweeps now reproduce exactly. They return 11 and 26
  nodes, and every node has a disposition. node01AB is read, cited and
  weighed.
- **B-2:** the timing sentence now claims only what node0110 pin 8
  says.
- **C-1 to C-7 and m-1 to m-13:** each is applied at the lines cited in
  §3.

**The new material holds up:**
- **The PRB log:**
  - Each of SEL1*, SEL2* and SEL3* has exactly 34 select falling
    edges, all in frame 108: one with the motor line at its on level,
    then 33 at its off level.
  - DF0 has 30 select edges, all with the motor off, in frames
    320–445, each group around step pulses. There is no motor-on
    select and no run of 32.
- **SRC-DK1:** reading node01AB as an abstention on the inversion is
  fair under B-iii (§4.2).
- **The CMake-native embedding** works under the project's
  `cmake_minimum_required(VERSION 3.20)`. In the trial the generated
  array was byte-identical to the input, and configure took 0.27 s.

**No new BLOCKING finding.** Two candidates were examined against the
2026-09-06 citation ruling and are classified with reasons (§4.6).

**Four conditions** are text edits to the ADR and the release document,
to apply before ratification:
- **C-1:** apply milestone rule 2's labelling to the new inference;
- **C-2:** state what the sources say next to C-DK2's motor-line
  argument (checklist item A-v);
- **C-3:** give the configure-time refusal a test, and make it fail
  closed;
- **C-4:** name the evidence behind one clause of acceptance 3.

---

## 2. What revision 3 adds (delta over attempt 2's §2)

Nothing architectural. The seam, the two CIA entries, the one call site,
the machine state and the test design are those attempt 2 found sound. Its
§6 Q1 staleness analysis still holds, and revision 3's D3 now states it
correctly. The new items:

1. **A source-conflict row, SRC-DK1.** node0111 and node01AB give
   different labels for the ID `$0000 0000`. The row has no model
   impact. It is PROPOSED in the state file
   (`HISTORICAL_BOOT_MILESTONE_STATE.md:244`).
2. **Host evidence about the identification sequence.** The research
   instrument `ks_prb.c` logs every change of the CIA-B port-B pins,
   sampled once per instruction, while running the gated sense-line
   emulation.
3. **A build-system guard (HAL-side, no ADR).**
   - A dedicated ignored build directory, `build-rpi4-kickstart/`.
   - A configure-time refusal when the ROM variable is set and the build
     directory is inside a git work tree and not ignored.
   - `.gitignore:29-30`.
4. **A new HAL invariant: the audio drain callback never prints.** A
   structural check is to pin it.
5. **A scope reduction.** The Paula TXD decoder is dropped.

**No new ADR is needed beyond ADR-0055**, for the reasons attempt 2 §5
gave, which revision 3 leaves untouched:
- the ROM path is a HAL build decision under ADR-0008, with no hardware
  fact in it;
- the UART hook applies C-AO-R1's ratified companion rule in R0447's
  existing shape.

Items 3 and 4 are recorded as Platform Output and HAL build conventions.
That classification is correct.

---

## 3. Attempt-2 findings: closure check, one by one

| # | Status | Evidence (ADR = `docs/adr/0055-disk-sense-lines-no-drive.md`; RD = the release document; G0 = `docs/research_gate0.md`) |
|---|---|---|
| **B-1** (sweeps from memory; node01AB unread) | **CLOSED** | (1) Complete hit lists: G0:56-90. **Re-run here:** sweep 1 `CHNG\|DSKCHANGE\|DSKRDY\|RDY-\|TK0\|DSKTRACK0\|WPRO\|DSKPROT` returns exactly 00FB 0110 0114 0117 012E 014A 018F 01A9 01AA 01AB 025F (11). Sweep 2 `…\|RDY[-*]\|…\|SEL[0-3]\|identification` returns exactly those 11 plus 000C 0042 0060 00A2 00A9 00AB 00AD 00F6 0102 0103 0104 0111 018B 0261 02C8 (26). The tables match the output node for node. node0112 and node0135 are stated as reached by links (G0:92-98). (2) node01AB cited at ADR:54-59 and weighed at :119-139; the SRC-DK1 row at :354 and state:244. (3) The "see below" attribution is corrected at ADR:44-46 and :50-53, and at G0:50-53 and :69. Checked against the HTML: node01AA's "ID" links to `node01AB.html`, and node0110's "identification mode" to `node0111.html`. (4) node0114 is used in D1 (:83-84, :99) and C-DK2 (:141-145), node01A9 in D2's not-DF0 row (:113), node00FB in D1 (:85). (5) Ground-truth lines at ADR:6 and RD:24-27. (6) The lesson, in the protocol's A-ii terms: G0:47-53. *Two refinements (m-4, m-10) and one related condition (C-2) are below. None re-opens the finding.* |
| **B-2** (timing citation) | **CLOSED** | ADR:204-209 is attempt 2's remedy sentence, verbatim. Checked: node0110 pin 8 reads "Guaranteed setup time is 1.4 usec. Guaranteed hold time is 1.4 usec." G0:62 disposes of pin 8 as "a system constraint, not a sense timing". *The ADR-0024 decision reference in the closing clause is imprecise (m-3).* |
| **C-1** (stored value; the public-entry contract) | **CLOSED** | ADR:154-166: "Staleness is made unobservable to the guest, not impossible to store". Outside readers are told to call `am_chipset_disk_sense` first, on ADR-0054 D4's model (verified: `docs/adr/0054-denise-deferred-quiet-run.md:545`). The `am_cia_port_a_pin` header annotation is added to the amendment surface (ADR:5). Attempt 2 offered two alternatives, and both are applied: the structural clause also forbids any `src/` caller from passing a CIA-A bit 2–5 (ADR:264). |
| **C-2** (overlay-hazard test blind to PA0) | **CLOSED** | Literal `0x3Cu` pinned (ADR:179-180, :262); PA0 in case 6's field assertions (:235-238); the reset form added as case 7 (:239-242), with the re-derivation site correctly cited (`am_memory.c:642-646`, verified). |
| **C-3** (acceptance 3 impossible as written) | **CLOSED** | RD:117-131 drops byte identity. It names the `nm` symbols and the named-difference rule, runs `check_rpi4_boot_image.sh` with its 1 MiB ceiling (`tools/check_rpi4_boot_image.sh`, the `-lt 1048576` test; current images are 517–525 KB), and keeps the tamper test. *A clause of the restated text needs its evidence named (new C-4).* |
| **C-4** (UART hook acceptance and register disposition) | **CLOSED** | Acceptance 7 is now `fifo_empty_drains = 0` with `max_drain_gap_us` < 144 µs (RD:150-153). Both counters exist (`am_audio_rpi4.c:315-318`, printed at `main.c:1164-1167`). The audio tap emits a sample every CCK whatever the channel state (`am_bus.c:180-195`, `am_bus.h:769`), so the ring is fed and the counter is meaningful on a silent guest. "REPLACES R0447's practice" is stated (RD:86-89). The quotation is now C-AO-R1's own row: `CUSTOM_CHIPSET_MILESTONE_STATE.md:704`, "under polled delivery every core wait feeds the FIFO", verified. The firing and disposition are at RD:94-98 and Gate 5 at :169-170. The invariant is at RD:90-93, and the Platform Output classification at :93-94. *Two precision items: m-6, m-7.* |
| **C-5** (TXD decoder) | **CLOSED** | Dropped; G8 is left with its owner (RD:82-84). |
| **C-6** (rule 1 claimed, not built; generator) | **CLOSED as design** | The build directory is named (RD:60-61). `.gitignore:29-30` lists `build-rpi4-kickstart/` and `kickstart_image.h`, both verified with `git check-ignore -v`. The configure-time refusal is specified (RD:62-65). The generator is named: CMake's `file(SHA256)` and `file(READ … HEX)`, with no Python (RD:55-59). **The refusal is a mechanism with no acceptance test and no failure mode specified (new C-3).** |
| **C-7** (rotated label) | **CLOSED** | Register row at state:246, with R0450's Gate 2 as owner and hardware evidence as second trigger; narrowed further at 0cce6dd1. Acceptance 6 states what a match proves and does not prove (RD:142-149). |
| m-1 | CLOSED | ADR:46-50 (node018F PA5 quoted in full, "an abstention on that case, consulted"), :112, :311-313. Quote verified. |
| m-2 | CLOSED | ADR:277-279 (`pra=FC` in GO, with its reason), :289-292 (the evidence replaces the ROM-intent sentence; "anything beyond that is HYPOTHESIS"). |
| m-3 | CLOSED | ADR:280-282, a single NO-GO. |
| m-4 | CLOSED | ADR:202-203. "Eighteen test files" verified: `grep -rl machine_state_equal tests \| wc -l` = 18. |
| m-5 | CLOSED | ADR:257-264, over all of `src/`, with the `tests/` exemption reasoned (`test_cia_core.c:152`, verified). |
| m-6 | CLOSED | ADR:181-195, the signature and the structural argument for discarding the status, citing `am_memory.c:540-551` (verified). |
| m-7 | CLOSED | ADR:94-104, configurations (i)–(iii); alternative (B) restated as (ii) (:307-308). *One alternative Francesco will ask about is missing (m-12).* |
| m-8 | CLOSED | ADR:88-92 quotes ADR-0031 D2's ratified wording (verified at `0031-disk-dma.md:132-134`); D4 names the question (:214-216). |
| m-9 | CLOSED | state:242-245 (C-DK1, C-DK2, SRC-DK1, D1's configuration), all PROPOSED. |
| m-10 | CLOSED | RD:165-168 (Gate 5 clean text plus `docs/adr_history.md`); RD:171-177 (one session, one image, the run order). |
| m-11 | CLOSED | RD:110-116. |
| m-12 | CLOSED | RD:129-131. The tamper copy goes in `/home/francesco/Amiga_ROM/`; verified that this directory is not in a git work tree (`git rev-parse` fails there). |
| m-13 | CLOSED | ADR:62-64 and G0:87 now quote node0111 in full; G0:94-95 quotes node0112 in full; every other elision is marked "…". *One pre-existing unmarked truncation elsewhere in G0 (m-11).* |

---

## 4. The new material, checked

### 4.1 The two sweeps

Both were reproduced exactly (table above).

**The dispositions:**
- **The on-topic nodes:** every one is USED (00FB, 0110, 0111, 0114,
  0117, 014A, 018F, 01A9, 01AA, 01AB) or is an index (025F, 0261).
  Checked: 0261's disk entries point at pages 335/370/336, which are
  0111, 01AB and 0114, all used.
- **The off-topic nodes:** each was checked against its actual matching
  line. Every "irrelevant" disposition is correct.
- **Three one-line reasons describe the node, not the matched text**
  (m-10).

**Probes outside both patterns**, run to test the completeness claim for
what the ADR actually decides:
- `I\.D\.` → 01A8 (Appendix H's menu) and 01AB;
- `MTR0|MTRXD|DSKMOTOR`, `internal drive|…|external disk` and
  `no drive|no disk…` → all nodes already dispositioned, except node0006
  and node027F (an index);
- `floppy|built-in` → **node0003 and node0006**, the corpus's direct
  statements of the built-in drive (m-4), and **node018E**, the Chinon
  timing diagrams (m-3).

None of these conflicts with any line value or decision. The two that bear
on D1's basis and on D3's absence claim are listed as minors.

### 4.2 SRC-DK1: node01AB against node0111, quote-checked, and whether "abstains" is fair

**Quotes** (ADR:54-64, G0:70 and :87): all verbatim against the node text.
The elisions are marked. The "Reserved ($0000 0000)" and "Amiga standard
3.25($FFFF FFFF)" rows are exact, including the missing space before the
parenthesis in the source.

**Is "node01AB abstains on the inversion" a fair B-iii reading? Yes.**
- **What node01AB says:** it names the line both "RDY" ("Read and save
  state of RDY"; "the serial input data is read on RDY (pin 1)") and
  "RDY-" ("Convert the 32 values of RDY- into a two 16-bit word"). It
  never says which electrical level is a 1 bit.
- **Both readings are open:** "the values of RDY-" can mean the level
  on the wire or the asserted state of an active-low signal. The node
  is therefore compatible with both answers, which is the protocol's
  own definition of an abstention (`GATE0_RESEARCH_PROTOCOL.md`, B-iii:
  "A source compatible with both answers is an abstention").
- **Why node0111 governs:** it is the only node that specifically
  constrains the mapping ("active low and must therefore be inverted to
  be consistent with the above table"). That is SRC-1's resolution
  pattern: the source that constrains the point wins over one that does
  not discriminate. It satisfies B-ii ("names WHY the winning source is
  more authoritative on that specific point").
- **The host evidence is correctly kept out of the weighing.** It
  appears only as "consistent with".
- **The label conflict is correctly separated.** "No drive present"
  (E) against "Reserved" (H) is recorded with no model impact. That is
  true: the model sets the level on the line, and never the label.

**What the text should still add (m-1).** The *literal* reading of
node01AB exists, and attempt 2 raised it: raw values, no inversion, so a
pulled-up unpopulated select would decode as "Amiga standard 3.25". B-ii's
spirit wants the rejected reading named, not only the winner. A one-clause
addition is also available that uses node01AB's own table as internal
evidence (B-i, "a worked example inside the source itself"):
- **Without inversion,** an absent unit and a standard drive would give
  the same raw all-ones. The ID would then fail at its one essential
  job, telling a drive from no drive.
- **With inversion,** an absent unit reads `$0000 0000`, the value
  node01AB reserves for no device. That is coherent with node0111's
  label.

### 4.3 The host evidence: `ks_prb.c` and `ks13_gated_prb_450.log`

**The instrument** (`research/Historical_Boot_Readiness/tools/ks_prb.c`):
- **What it computes:** the PB pin byte as `(prb & ddrb) | ~ddrb`, which
  is correct for PB3–PB5 (they are not PBON bits). Before every
  instruction it runs the same `sense_refresh` as `ks_gated.c`, which
  attempt 2 verified implements D2/D3 exactly (`:42-48`). It logs a line
  whenever the pin byte changes (`:106-107`).
- **Resolution: one instruction.** A select pulse made entirely inside
  one instruction would be invisible. Example: a `MOVE.L` to `$BFD100`
  writes PRB twice, because `$BFD102` also decodes to PRB. The exact
  34-edge count on SEL1–3* shows that none was hidden there. The limit
  should still be stated (m-9).

**What the log shows (re-counted by script from the 277 `PRB` lines):**

| select | falling edges | with MTR* = 0 (motor on) | with MTR* = 1 | frames |
|---|---|---|---|---|
| SEL0* (DF0) | 30 | 0 | 30 | 320, 321, 322, 323, 324, 349, 445, each around STEP pulses with DIR toggling |
| SEL1* | 34 | 1 | 33 | 108 only |
| SEL2* | 34 | 1 | 33 | 108 only |
| SEL3* | 34 | 1 | 33 | 108 only |

**Per unit at frame 108:**
1. MTR* goes low;
2. a select with the motor on (node01AB step 2);
3. deselect and MTR* high in **one** write (steps 3 and 4 merged: pins
   `6F→FF`);
4. a select with the motor off, then a deselect (steps 5–6);
5. 32 select/deselect iterations (steps 7–9).

That makes 34 select falling edges: 1 + 1 + 32.

**The ADR's description is correct, with two precision points:**
- **(a)** "runs **exactly** node01AB's sequence" (ADR:132) overstates it,
  since steps 3–4 are one write. Say "node01AB's (and node0111's)
  sequence, steps 3–4 in one PRB write".
- **(b)** ADR:54-56 paraphrases node01AB as "motor on, select, deselect,
  motor off, then 32 … iterations". That drops steps 5–6, the motor-off
  select, which is the select D2's own count relies on ("the motor-on and
  motor-off selects plus 32 reads"). The paraphrase gives 33, and D2
  says 34 (m-2).

**"And on DF0 none of that pattern": confirmed.** DF0's 30 edges are all
motor-off. They come in short groups with step pulses, and there is no
motor-on select and no run of 32.

**Evidence against inference (milestone rule 2).**
- **Observed:** SEL1–3* are selected in that sequence at frame 108 and
  never again in 450 frames. DF0 is selected repeatedly from frame 320
  onward. The boot does not stall (`stopped=0` at every status line).
- **Inferred:** "the ROM treats the all-ones answer as 'no standard
  drive'" (ADR:137-139). That is an interpretation of what the ROM
  concluded, and a sound one. The strongest support is the *contrast*,
  which the ADR does not state: the unit that exists (DF0) is
  re-selected; the three identified units never are. But a conclusion
  about what Kickstart concluded is exactly the class that rule 2 wants
  labelled HYPOTHESIS. The ADR itself uses that convention at Context
  :19-20 ("What the probe concludes is not decoded; that it passes is
  observed") and at D6 :291-292.
- **ADR:139 labels the conclusion "evidence, not a source".** The
  "not a source" half is right. The "evidence" half is the wrong class
  for the interpretive clause. D1(ii)'s "the ROM believes a diskette is
  present" (:100) is the same kind of claim. **→ C-1.**

**Provenance (m-9):**
- **The library is not stated.** The status lines show `dmacon=02D0`
  and `bplcon0=0302` at frame 400, the unpatched library's end state,
  not the LINE-fixed `03D0`. So the run used the current main library,
  but the ADR should say so, with the build command (state §4's
  `ks_dryrun` line applies unchanged).
- **The tool's header** still says "Not part of the repository" (`:3`),
  which is false now that it is committed, and carries a stale "C-6c"
  tag (`:40`).

### 4.4 The D1 configuration alternatives

(i), (ii) and (iii) are stated with reasons, and the alternative (B) is
aligned (:307-308). Three points:
- **(ii)'s wording:** "(PA2 = 1 on DF0)" under a configuration with no
  DF0 should read "(PA2 = 1 with SEL0* low: nothing answers, the
  pull-up)". Folded into C-1 together with "believes".
- **A missing alternative (m-12).** The explain-ratifications rule wants
  the decision handed over with its alternatives. The one Francesco is
  most likely to ask about is missing: **(iv) DF0 with a medium**,
  rejected for R0449 because the ADF layer is release 2 (D4 already
  says so).
- **D1's corpus basis could be direct (m-4).** node0003 ("Built-in 3.5
  inch double sided disk drive with expansion floppy disk ports for
  connecting up to three additional disk drives") and node0006 ("Floppy
  disk storage is provided by a built-in, 3.5 inch floppy disk drive … Up
  to three extra 3.5 inch or 5.25 inch disk drives can be added to the
  Amiga") say directly what D1 currently infers from a connector
  listing. node0114 itself carries no machine qualifier (Appendix E Part
  3, "certain internal connectors", node00F3).

### 4.5 The release document

**Acceptance 3 (RD:117-131).** Restated correctly (C-3 closed). The
clause "every existing target stage is unchanged in behaviour" has no named
evidence. The one-session run sheet runs only the Kickstart image, whose
R-PO stages are compiled out, and host `verify` cannot run target stages.
As written, the criterion cannot be decided at Gate 4 (condition-trigger
discipline). **→ C-4.**

**Acceptance 6 (RD:139-149).** It states what a match proves; that
closes attempt 2's C-7. "≈ 8 s after the Kickstart stage starts" has no
tolerance. Either say it is informational or give a band (m-8).

**Acceptance 7 (RD:150-153).** Measurable (see the C-4 row). The stretch
needs a defined start (m-6):
- the stage begins with a 256 KB `am_memory_load_rom` copy and a reset
  while the sink is live;
- R0447's own procedure resets the counters and primes the governor
  before measuring (`am_audio_rpi4_reset_counters`, `gov_prime()`,
  `main.c:1155-1158`).

State that the Kickstart stage does the same, and whether the status
line's figure is cumulative from that point.

**The C-6 build-directory design and `.gitignore`.**
- **The ignore list works:** `git check-ignore -v` confirms both patterns
  (`.gitignore:29` matches `build-rpi4-kickstart/…`; `:30` matches
  `kickstart_image.h` at any depth). The staged image goes to
  `~/aminds-target-images/`, outside the tree.
- **The refusal (RD:62-65) is the part that makes milestone rule 1
  "built, not claimed".** Yet:
  - it has **no acceptance test**, unlike the sha refusal;
  - its **ordering** relative to header generation is unspecified. The
    refusal must fire before `kickstart_image.h` is written anywhere
    un-ignored;
  - its **failure mode** is unspecified. Measured here, `git
    check-ignore` returns 0 when a path is ignored, 1 when it is not,
    and **128 outside a repository or on error**. If git is missing,
    `execute_process` fails. An implementation that reads "any failure"
    as "not in a work tree" fails **open**.
  - the check is sensitive to how the path is passed. A trailing-slash
    pattern matches a path given without the slash only when the
    directory exists. It does exist at configure time, but passing the
    path with a trailing slash is the robust form (measured: a missing
    dir without the slash gives 1, with the slash 0).
  - git becomes a configure-time dependency whenever the variable is
    set. RD:57-58's "no new tool" is true of Python and should say so of
    git.

  **→ C-3.**

**The CMake-native embedding. Sufficient.**
- **The version floor holds:** both CMake projects declare
  `cmake_minimum_required(VERSION 3.20)`
  (`CMakeLists.txt:1`, `src/hal/rpi4/CMakeLists.txt:24`; installed
  3.31.6). `file(READ … HEX)` and `file(SHA256 …)` are long-standing, and
  the size check the release document also requires is `file(SIZE …)`,
  available since 3.14.
- **Tried out, never on the ROM:** a scratch project at the 3.20 floor
  with `file(SIZE)`, `file(SHA256)`, `file(READ … HEX)`, a
  `string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," …)` pass and a
  `file(WRITE)`, run on a random 262,144-byte file, not the ROM.
  Configure took 0.27 s and produced a 1.31 MB header. A C program
  compiled against it found the array **byte-identical** to the file.
  The scratch directory was deleted afterwards.
- **Image size:** 517–525 KB today plus 256 KB of `.rodata`, which fits
  under the 1 MiB ceiling. The SIMD check in `check_rpi4_boot_image.sh`
  disassembles code sections only (`objdump -d`), so the ROM bytes in
  `.rodata` cannot trip it.

**The one-session run sheet (RD:171-177).**
- **It is sound:** one image, the standing first test first, the hand
  photographed, ≥ 60 s of status lines, the whole UART pasted. It
  covers acceptance 4–7 in one session, so the scarcest-resource rule
  is met.
- **One cross-reference (m-13).** Acceptance 5's opening line prints
  the reset SSP/PC. As register values these are admissible evidence
  under milestone rule 1. Numerically, they are the ROM's first two
  longwords, the "identification words" on which Francesco's ruling is
  still open (state §3, the M-8 row). The committed UART log should
  follow that ruling; the alternative is printing only the sha prefix
  and the PC.

**Staleness inside the release document (m-5):**
- RD:45 says "D5's ten cases", but the ADR now has eleven;
- RD:158-159 says "Gate 1 … ADR-0055 rev 2" and "attempt 2 pending",
  while RD:3-11 says attempt 3 is pending;
- the state file's §5 ledger row for R0449 still reads "Gate 0 in
  progress".

### 4.6 Blocking candidates examined and not raised (the 2026-09-06 ruling applied)

1. **node0114 as the basis for "the reference A500's" internal drive**
   (ADR:83-84, :99).
   - **What node0114 carries:** exactly what it is cited for, an
     internal disk connector (J10) with SEL0B*, CHNG*, TK0*, WPRO*,
     RDY* and MTR0D* (verified pin by pin).
   - **Where "A500" comes from:** the generic-to-reference reading the
     project applies to every AHRM statement without a model qualifier.
     Appendix E marks models where they differ (node00FB: "For A1000,
     A500, A2000 and A3000 with A2000 and A3000 differences noted").
     node0114 marks none.
   - **Why not blocking:** the node carries the claim, so this is not a
     misattribution. The direct statements exist (node0003 and node0006)
     and should be cited instead (m-4).
2. **"which ADR-0024 D4 places at least one E period after the PRB
   write's own anchor"** (ADR:207-209; attempt 2's own remedy wording).
   - **What ADR-0024 carries:** the claim. D4 moves every CIA transfer
     to the E anchor ("every CIA access completes exactly on an E
     boundary"). D2 gives the 5..9 CCK cost, whose floor makes two
     successive CIA accesses at least one E period apart.
   - **Why not blocking:** the document is right and the decision
     exists; only the decision reference is incomplete. Cite "D2/D4"
     (m-3).
3. **node0114's "not the MTRXD* flip-flop the identification sequence
   initialises through"** (ADR:142-144).
   - **What node0114 carries:** MTR0D* on pins 4 and 16, and no MTRXD*.
     The contrast is the ADR's own inference, not attributed to the node
     as a statement.
   - **The real defect** is what is left unsaid beside it (A-v). That is
     C-2.

---

## 5. Findings

### BLOCKING

None.

### CONDITIONS (to apply before ratification; text edits to the ADR and the release document)

**C-1. Milestone rule 2: separate what the PRB log shows from what is
inferred from it.**

- **Split D2's host-evidence paragraph (ADR:131-139).**
  - *Observed (evidence, model + ROM):* the sequence on SEL1–3* at
    frame 108, 34 select edges each; none of it on DF0; DF1–3 never
    selected again in 450 frames, while DF0 is selected from frame 320
    onward with step pulses; no stall.
  - *Inferred (HYPOTHESIS, consistent with the observation and with
    node0111's inverted reading):* that the ROM concluded "no drive" on
    DF1–3.
- **"Exactly"** becomes "steps 3–4 in one PRB write".
- **The same labelling** applies to D1(ii)'s "the ROM believes a
  diskette is present (PA2 = 1 on DF0)" (:100): observed, it arms a read
  and stalls; the pull-up line reads 1 with SEL0* low.
- **State the PRB run's library and build command** (the current main
  library, as the frame-400 `dmacon=02D0` shows).

The C-DK2 register row's "Kickstart 1.3 does not identify DF0" should say
"(host PRB log, 450 frames)".

**C-2. C-DK2's basis: state what the sources say beside the motor-line
argument (A-v).**

C-DK2 (ADR:141-145) rests "whether an internal drive presents an ID
stream is not in the corpus" partly on node0114's MTR0D*. The adjacent
statements are not mentioned:
- **node018F PB7:** "Each drive will latch the motor signal at the time
  its select signal turns on", which does not exclude the internal
  drive;
- **node01AA MTRXD-:** "This is the motor control line for all four
  disk drives" and "All external drives must have logic equivalent to a
  D flip-flop".

*Required:*
- rest the "not in the corpus" statement on what the corpus positively
  says about the ID mechanism's scope:
  - node0111's "from an external device";
  - node01AB's placement under the *External* Disk Connector Interface;
- quote node018F PB7 and node01AA's MTRXD- beside it;
- mark the MTR0D* contrast as an inference (or drop it).

The convention itself, RDY* = 1 on DF0, and its register row are
unchanged.

**C-3. The configure-time refusal needs a test and a stated failure
mode.**

This is the construction that makes milestone rule 1 hold. RD:62-65 must
specify:
- **ordering:** the refusal runs before `kickstart_image.h` is written
  (reading the ROM into memory first is harmless; writing the header
  first is not);
- **fail closed:**
  - if git is unavailable, refuse;
  - if the build directory is inside a work tree and `check-ignore`
    returns anything but 0, refuse;
  - allow only when git positively reports the directory outside every
    work tree;
  - pass the path with a trailing slash;
- **the dependency:** git is a configure-time dependency whenever
  `AMINDS_KICKSTART_ROM` is set.

Acceptance 3 gains one step: configure with the variable into an
un-ignored directory inside the work tree. It is **refused, with the
reason, and no header is written.** Use a scratch directory name that is
not on the ignore list, and delete it afterwards.

**C-4. Acceptance 3's "every existing target stage is unchanged in
behaviour": name the evidence.**

The target session runs only the Kickstart image, which compiles the R-PO
stages out, so no Gate 4 step observes this clause. Either:
- **(a)** restate it as a reasoned, checkable claim with named evidence:
  - the WITHOUT image differs only by the named items;
  - ADR-0055's derivation changes a CIA-A PRA read only while CIA-B PB3
    is an output driven low;
  - host `verify`'s goldens and frozen guests, which include the target
    stages' guests, are bit-identical (acceptance 1);
  - no existing stage's guest drives PB3 low, and the Gate 4 record
    says how that was checked;
- **(b)** add the WITHOUT image to the target session.

(a) is sufficient and costs no session.

### MINOR

- **m-1** SRC-DK1 (ADR:126-131, state:244):
  - name node01AB's literal no-inversion reading and its consequence
    (pull-up all-ones would decode as "Amiga standard 3.25") as the
    reading rejected;
  - optionally add §4.2's internal-coherence clause (B-i).
- **m-2** ADR:54-56's paraphrase of node01AB omits steps 5–6 (the
  motor-off select and deselect). It then counts 33 selects where D2's
  own count, correctly, has 34.
- **m-3** D3's timing sentence (ADR:207-209):
  - cite "ADR-0024 D2/D4" (D2's 5..9 CCK floor, D4's anchor);
  - add, next to the absence claim (A-v), the timing the corpus *does*
    give in the disk-timing node **node018E**, which neither sweep
    reaches: the Chinon diagrams time DRIVE SELECT → STEP (1 µs min)
    and STEP → TRACK 00 (4 ms max), and say "avoid using this
    information in applications". None of these times a sense output
    against a select, so the absence claim holds. Disposition node018E
    in G0.
- **m-4** D1's basis (ADR:83-86, :99):
  - cite node0003 and node0006, the direct "built-in … floppy disk
    drive" and "up to three additional/extra" statements;
  - say that node0114 is Appendix E's unqualified internal-connector
    listing, read for the reference machine;
  - add both nodes to the ground-truth lines.
- **m-5** Staleness: RD:45 ("ten cases" → eleven); RD:158-159 (rev 2 /
  "attempt 2 pending"); the state file's §5 ledger row for R0449 ("Gate
  0 in progress").
- **m-6** Acceptance 7: define the stretch. Counters are reset after the
  Kickstart stage's load, reset and governor prime (R0447's procedure,
  `main.c:1155-1158`). The status line's figure is cumulative from
  there.
- **m-7** Name the structural check that pins "the drain callback never
  prints" (RD:92-93): what it greps and which gate runs it. It is
  HAL-side, so it belongs in the cross checks
  (`check_rpi4_boot_image.sh` or a sibling), since host `verify` does
  not build the HAL.
- **m-8** Acceptance 6's "≈ 8 s": informational, or give it a band.
- **m-9** `ks_prb.c`: correct the stale header ("Not part of the
  repository", `:3`) and the "C-6c" tag (`:40`). State the
  per-instruction sampling limit next to the 34-edge count in D2 or D6.
- **m-10** G0 sweep-2 one-line reasons: they should describe the matched
  text. The dispositions themselves stand.
  - node018B: the hit is POTGO bits 07-01, "chip revision
    identification number", not "identification of controllers";
  - node000C: the hit is the exception frame's "type identification";
  - node0060: the hit is STRLONG's "identification" (the node also
    lists DENISEID);
  - node00A9: the hits are the ZDBPSEL bitplane-select bits.
- **m-11** G0:114: *"only valid when the motor is ON."* The source
  continues ", at other times configuration information may obscure the
  meaning of this input". Mark the elision (m-13's class; pre-existing
  text).
- **m-12** D1's alternatives: add **(iv) DF0 with a medium**, rejected
  for R0449 because the ADF layer is release 2 (D4), so that Francesco's
  choice arrives with every obvious alternative (explain-ratifications
  rule).
- **m-13** Acceptance 5's opening line (reset SSP/PC): note the link to
  the open §3 question on identification words before the target UART
  log is committed, or print only the sha prefix and the PC.

---

## 6. §7.3, the boundaries, the ADR need and the Gate 3 model (delta over attempt 2 §5)

**§7.3.**
- **Historical Fidelity:** unchanged. Every line value is sourced or a
  registered convention. SRC-DK1 has no model impact.
- **Architectural Correctness:** the seam is unchanged and sound.
- **Maintainability:** improved by dropping the TXD decoder.
- **Reproducibility:** needs the PRB run's library and command stated
  (C-1, m-9).
- **Performance:** one compare per CIA-A PRA read. No per-step sampler
  any more.
- **Development Convenience:** decides nothing.

**Boundaries.**
- **§14.2, §14.3, §15.6, §16.2, §16.3:** as attempt 2 found. Revision 3
  changes no module relationship.
- **§14.4 HAL:** untouched. The configure guard, the generated header
  and the UART hook all live in `src/hal/rpi4/` and its build (ADR-0008).

**ADR need.** ADR-0055 is the ADR, and nothing in revision 3 needs
another. The build guard and the drain invariant are HAL conventions,
correctly classified.

**Gate 3 model.** I agree: Opus, `gate-new-mechanism-implementation`.
Nothing here needs Fable.

**Backward flags.** None. Gate 0's scope and Gate 1's specification stand.
The conditions are text and acceptance edits inside them.

---

## 7. What ratification needs

1. C-1 to C-4 applied to the ADR and the release document (and C-1's
   wording carried into the C-DK2 register row).
2. The minor findings folded in (m-5's staleness and m-12's alternative
   are the ones Francesco will see).
3. No re-attempt of Gate 2 is needed for these. The conditions are
   self-contained edits the invoking session can apply and record, with
   the attempt history moving to `docs/adr_history.md` at Gate 5.

None of this changes a line value, the derive-at-read seam, the
eleven-case test design, the measured GO, or the release's scope.

---

**Gate 2 verdict (attempt 3): PASS WITH CONDITIONS (C-1…C-4).** This is a
recommendation for Francesco's approval, not a completed gate pass.
Ratifying ADR-0055, including D1's machine-configuration statement, and
approving R0449's Gate 1 are his decisions.
