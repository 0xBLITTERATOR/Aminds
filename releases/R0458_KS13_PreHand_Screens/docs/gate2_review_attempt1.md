# R0458 — Gate 2 Architecture Review: ADR-0027 Amendment A1, attempt 1 (blind)

**Configured model and effort (read, not assumed):** the project's
`.claude/settings.json` has only a `permissions` block. It carries no
model or effort key. The user-level `~/.claude/settings.json` sets
`"model": "claude-fable-5-1[1m]"` and has no `effortLevel` key. This review
ran as the `gate-architecture-review` subagent on its frontmatter model,
Opus (Opus 5), at the default effort. **Max effort is not claimed.** No
fallback was observed. The Machine Timing design-phase override does not
apply, because that phase closed on 2026-08-24.

**Scope.** "Amendment A1 (R0458, PROPOSED 2026-09-11)" in
`docs/adr/0027-copper.md`: lines 405–564 and the status line, line 20, at
commit `4cf368c3`. The rest of ADR-0027 was read as context. The inputs
were `docs/research_gate0.md`, the release document, Manifest §§4.3.1, 6.4,
7.2–7.5, 11, 14, 15.6, 16, 24 and 28.3, `GATE0_RESEARCH_PROTOCOL.md`
(Families A and B, the admitted class), the R0411 Gate 2 reviews, and the
active state file's register. The review is blind: no other review of A1
existed. Note: `main` moved to `0321e84d` during this review. That commit
adds `docs/evidence_fsuae_2026-09-11.md`, which is outside A1's reviewed
text but is referred to where it bears on a finding.

---

## Verdict: FAIL — three BLOCKING citation defects. The engineering is endorsed.

The root cause is right. I reproduced it independently at `4cf368c3`, and
the halt is the right correction. **But A1.2 cites three things that do not
carry what A1 says they carry.** Under Francesco's 2026-09-06 ruling, each
of these is BLOCKING regardless of its weight:
- WinUAE 5.0.0 does **not** resume a stopped Copper on a CPU strobe (B-1);
- node00AC does **not** print the emulators' boundaries (B-2);
- Francesco's real-A500 recollection is **not on the record** (B-3).

The repairs are textual, and none of them changes A1.3's decision. Nine
conditions follow. The heaviest are:
- the SKIP interaction A1 does not state (C-4);
- a test blast radius twice what A1 lists, including a suite outside the
  Copper's own (C-6);
- R0454's pre-declared Kickstart readings, which A1 would make vacuous in a
  shared image (C-8).

## 1. What is genuinely new

- **One new Copper state, `HALTED`.** It is the first model state reachable
  only through a guest error. It is left only by the existing reload paths.
- **The first chipset convention decided partly on emulator source code**
  (C-3), together with the admitted class (original Commodore software on
  original hardware).
- **Nothing else.** There is no new participant, no new call edge, no bus,
  arbiter or HAL change, and no new CPU state. It is the re-decision of a
  convention, CC-18, that ADR-0027 itself left open with a hardware
  trigger.

## 2. Root cause: reproduced independently (question 1)

**Method.** I made my own detached worktree at `4cf368c3`. Its machine
sources are byte-identical to the investigation's base `96cd5df3`. I wrote
my own patch of A1.3 as written:
- the enum value after WAKEUP;
- a refused MOVE sets HALTED;
- `cop_tick` returns while HALTED, after the VB reload and before the WAIT
  test.

The patch has three modes: 0 = CC-18, 1 = A1.3, and 2 = VB-only, where a
strobe is ignored while halted. I wrote my own probe, and built it Release
(-O3). Everything is under `scratchpad/g2r0458/` and
`scratchpad/build-g2r0458/`. Nothing was committed.

| fact | result |
|---|---|
| CC-18 per-frame sequence | reproduced exactly: 17,097 illegal MOVEs/frame (f111), 426 CPU steps/frame, green HAM (`$4C0`) at f259, `$780/$380` bands from f267, hand at f394, longest step **68,239** (f248) |
| writer 1 | GfxBase+`$26` (gb_copinit) = `$420` and GfxBase+`$32` (gb_LOFlist) = `$4C0` at f110; the free MemChunk at `$480` reads next 0, bytes `$7FB80`, so copinit ends at `$480` and `$4C0` lies 64 bytes past it; `$4C0–$53F` all zero; the VBL server (CPU step at `$FC6D6C`) writes COP2LC `$4C0` |
| writer 2 | long at 4 = `$00C00276`; gb_LOFlist = `$00C00276` after LoadView; COP2LC becomes `$00276` (the 3-bit COP2LCH, node0050) |
| a third bad pointer (m-2) | COP2LC `$474 → $000` at f109 v186 (the same VBL server copying a still-NULL gb_LOFlist); the first illegal MOVE, from PC 0, is at f109 v273 h94 |
| 68 k-CCK steps are Copper denial, not STOP | a stopped CPU is stepped one CCK at a time (`am_machine.c:343`, clause (i)); under A1.3 the longest step falls to **248** (f203) |
| A1.3 sequence | black → `$444` → `$888` → white → **hand at f212**; zero frames with `$4C0/$780/$380`; the hand is **pixel-identical** to CC-18's (the investigation's `f394.ppm` and `f212.ppm`, and both `f600.ppm`, compared with `cmp`) |
| **VB-only variant** | **byte-identical to A1.3 over 600 frames; CPU strobes while halted: 0.** The ROM does not discriminate the strobe exit (B-1) |

**Is CC-18 the first divergence?** Yes, for everything visible. Each
pointer is ROM arithmetic, traced to its writer, and the zeroed content is
exec's. The only earlier model convention in play is CC-17's zero PC at
f109, and its window is invisible (white). One alternative the record does
not close: a model defect upstream could make intuition's first View empty,
which is the `$276` path. It does not matter, because the `$4C0` path is
unconditional graphics-init arithmetic and carries the argument alone
(m-2).

## 3. Primary sources (question 2)

I checked every cited node against the decoded corpus (`ahrm_full/`) and
re-ran the sweeps. `copper` returns 81 nodes and the CDANG family 10. Two
copper hits are not dispositioned, node0036 and node0047; both are
irrelevant (m-4).

| node | cited for | carries it? |
|---|---|---|
| 0052 | the gate, "cannot be written by the Copper" | yes ($40–$7E when CDANG = 0; $00–$3E "cannot affect at all") |
| 0029 | the gate | yes ("allows the Copper to access the blitter hardware"; cleared at reset) |
| 004B, 0057 | the documented stops | yes (the impossible WAIT; COPEN) |
| 0050, 0051 | the reload paths | yes, and 0050 adds "no matter what the Copper is doing" to the VB restart, which is unused support for the VB exit |
| 002A | the cycle shape | yes (RD moved at IR2 time) |
| 00AC | "exactly" the emulators' boundaries | **no, B-2** |

**Silence: confirmed.** No node says what follows an illegal MOVE.

**node0057's reinterpretation is justified, but A1 under-argues it.** The
node says "No stop instruction is provided … You can also stop the Copper
by disabling …". The word "only" is absent: ADR-0027's "enumerating the
only two stop mechanisms" (lines 191–192, 301) was an inference. A1.2 says
only that the sentence "describes the documented instruction set". It must
also retract the "only" explicitly and answer R0411's F-3, which used that
reading to rule the halt a §6.4 violation (C-1).

**A second text also reads against the halt and is not dispositioned
(C-2).** node0050 says "Instruction fetch continues sequentially until the
Copper is interrupted by another jump address strobe". Read literally, it
excludes WAIT as well, so it describes sequencing, not an exhaustive list of
states. Either way, it has to be named before A1.2 can say "Nothing points
the other way" (line 475).

## 4. Secondary sources and epistemic status (question 3)

**WinUAE 5.0.0.** Provenance was verified: the raw `custom.cpp` at tag
`5.0.0`, fetched now, has the same md5 as `g4tv1_src/winuae_500_custom.cpp`.
- `test_copper_dangerous` (:8204–8213) and the MOVE path (:10687–10690) are
  cited correctly: the IR2 cycle is charged before the stop.
- **But `COPJMP` keeps a stopped Copper stopped on any non-vblank strobe.**
  Line :8306 reads `bool wasstopped = cop_state.state == COP_stop &&
  !vblank;`. Lines :8358–8361 read `if (wasstopped) { /* dma disabled,
  copper idle and accessed both COPxJMPs -> copper stops! */
  cop_state.state = COP_stop; }`.
- `DMACON` (:8412–8428) and `compute_spcflag_copper` (:11046) never leave
  `COP_stop`.
- The only exit is `COPJMP(1, 1)` from the vblank, at :13548 and :14340.
- **So 5.0.0 implements A1.4(b), VB-only.**

**WinUAE master (2026).**
- A strobe resumes: `COPJMP` sets `startstrobe`, :2936–2963.
- Its cycle-exact stop is not "an unsatisfiable `COP_INS_WAIT`". That form
  exists only in `immediate_copper`'s custom-disabled path (:2874). In the
  cycle path, `validmove` is false and the IR1 fetch is never re-armed
  (:9118–9126, :9134).

**vAmiga (MPL-2.0).**
- It halts after fetching IR2 (`CopperEvents.cpp:144`).
- It resumes on a CPU strobe via `CopperRegs.cpp` `pokeCOPJMP1/2` →
  `switchToCopperList` → `COP_REQ_DMA`. That file was not in the evidence
  set; I fetched it from master.
- The revision is not pinned.

**The ROM inference (the admitted class): sound for the gross outcome.** An
original 1.3 A500 does not show the green HAM frame or the bands. Both
require the Copper to run past 503 illegal MOVEs from `$4C0`, or 99 from
`$276`. So an illegal MOVE does not let the Copper continue through the
following memory. What the inference does **not** decide:
- strobe versus VB exit (shown identical above);
- the halt instant;
- the COPEN behaviour.

The reliability evaluation is otherwise complete: sha256, decoded offsets,
and the marker experiment.

**Epistemic status.** A convention with a hardware trigger is the right
status. It is exactly what the admitted class's terms require. Two
qualifications:
- **The independence claim (line 468) is not established.** Both emulators
  implement the identical three-way rule, no basis is cited for
  "hardware-calibrated", and FS-UAE (`0321e84d`) runs WinUAE's core. So it
  corroborates WinUAE, not a second line (B-iii; C-2).
- **This is the first chipset decision resting on emulator source.** Prior
  ADRs record "Emu68/WinUAE not consulted" (ADR-0037:72, ADR-0039:81,
  ADR-0040:63, and others), and the Emu68 approval covers CPU work. The
  admission needs to be put to Francesco, not assumed (C-3).

## 5. The decision A1.3 (question 4)

**Endorsed as a mechanism:**
- the MOVE's two slots are consumed, as in all three secondary
  implementations;
- off the bus, with the HALTED return placed after the VB reload;
- the VB reload clears HALTED whatever DMACON holds, which matches
  node0050's "no matter what";
- a CPU strobe in either direction resumes it, through the existing
  `am_chipset_custom_strobe` entry.

It adds no new edge. The reset state and FETCH1's pin are unchanged.

**Left-open details: acceptable.** The halt instant and the COPEN toggle
are not exercised by Kickstart. The model's choice (a halted Copper stays
halted across a COPEN toggle) matches WinUAE and differs from vAmiga. It
must be pinned by a test (C-6). **The strobe exit now belongs on that list
too** (B-1).

**Interactions:**
- **SKIP: a divergence A1 does not state (C-4).** The model's SKIP is
  `cop_pc += 4` and never fetches the skipped pair (D4). In all three
  secondary implementations the skipped instruction is fetched, and the
  danger test precedes the skip:
  - WinUAE 5.0.0:10687 before :10693;
  - vAmiga :144 before its `skip` test;
  - master: `validmove` ignores `skiplatch`.

  So a satisfied SKIP over a protected MOVE halts everywhere except in the
  model.
- **WAIT/BFD (ADR-0036):** no interaction. HALTED returns before the WAIT
  test.
- **CDANG set:** $40–$7E is allowed, so no halt. $00–$3E halts regardless,
  so a list writing COPCON now halts (a flipped assertion). **SRC-2's
  boundary now decides halting**, not just a lost write, which raises that
  row's stakes (C-5).
- **Zero-PC reset:** the Copper halts at the first zero pair and is
  re-armed each VB. Kickstart 1.3 exercises this window at f109 (C-5).
- **Bus and blitter:** a halted Copper claims nothing, so CPU and blitter
  get the even slots. No code is needed.

**Other `cop_state` users:**
- `am_ep_cop_class` (`am_chipset.c:9134–9145`, `AM_ENGINE_PROFILE` builds)
  would classify HALTED as class 2, "fetching";
- the header comments `am_chipset.h:1126–1131` ("THERE IS NO HALTED
  STATE") and `:1588` ("one of the four"), and `cop_execute`'s CC-18 block
  (`am_chipset.c:4131–4140`), need rewriting (m-3).

There is no save state. The equality suites memcmp the struct, so they
cover it for free.

## 6. §7.3, boundaries, ADR need

- **§7.3.**
  - Historical Fidelity: improved on the only admissible evidence. The
    strobe-exit detail rests on a generic primary reading plus two of three
    secondary implementations, and is left open with the trigger.
  - Architectural Correctness: unchanged.
  - Maintainability: one enum value, two branches.
  - Reproducibility: deterministic.
  - Performance: one compare inside the enable gate; owed a measurement
    (C-9).
- **Boundaries.**
  - §14.2, §14.3 and §14.4: not touched (model only; no HAL).
  - §15.6 State Ownership: `cop_state` stays chipset-owned. Its writers are
    `cop_execute`, `cop_tick`, the strobe entry and reset, all inside the
    chipset.
  - §16.2 and §16.3: the halt's exits are the existing memory→chipset
    strobe edge and the tick. There is no new coupling.
- **§7.5: no new ADR.** This re-decides a convention ADR-0027 owns, with
  its own trigger. It introduces no component, participant or boundary.
  The vehicle is an amendment, as at ADR-0036 A1.
- **§28.3:** its own release is correct (a validated machine behaviour
  changes, and new acceptance tests are required).
- **Gate 3:** needs no Opus escalation (the mechanism is trivial). Record
  that in the release document.
- **Nothing sends the release back to Gate 0.** Gate 1 changes are C-5 to
  C-9.

---

## Findings

### BLOCKING

**B-1 — WinUAE 5.0.0 is cited for a strobe exit it does not implement.**
- **Locations:** `docs/adr/0027-copper.md:468–474` ("both stop the Copper …
  until a COPJMP strobe or the vertical blank") and `:518–521` (A1.4(b)
  rejected because "both secondary implementations also resume on a jump
  strobe"). Source: `research_gate0.md:295–297`.
- **Evidence:** WinUAE 5.0.0 `custom.cpp:8306`, `:8358–8361`, `:13548`
  (§4).
- **Repair:**
  1. State the three implementations accurately: 5.0.0 is VB-only; master
     and vAmiga resume on a strobe. Cite master's `COPJMP` and vAmiga's
     `CopperRegs.cpp`, each at a pinned revision.
  2. Re-argue A1.4(b) on node0050/node0051 ("loaded into the Copper program
     counter … from which its next instruction will be fetched") and
     node0056/node002A ("known state"), with master and vAmiga as
     corroboration.
  3. Record 5.0.0 as the dissent (B-iv).
  4. State that the Kickstart boot does not discriminate (the VB-only
     variant is identical).
  5. Add "whether a strobe exits the halt" to A1.3's left-open list, with
     the same trigger.

  The decision itself can stand.

**B-2 — "Their register boundaries are exactly AHRM Appendix C's
(node00AC)".**
- **Location:** `:471–472`; source `research_gate0.md:300–302`.
- **The problem:** node00AC prints the OCS range with CDANG set as
  "$DFF03E through $DFF07E", a lower bound of $03E and not $040. It also
  prints an ECS CDANG-clear clause ($03E–$07E accessible) that neither
  emulator implements: both treat everything below $80 as illegal.
  ADR-0027's own SRC-2 text (`:369–373`) records node00AC as a third,
  different statement.
- **Repair:** say that the OCS boundaries match node0052 (the model's SRC-2
  reading) and node00AC's ECS CDANG-set clause, and that node00AC's $03E
  bound and its ECS-clear clause differ.

**B-3 — Francesco's recollection is cited, but it does not exist on the
record.**
- **Locations:** `:466–467` ("Francesco's recollection of the real A500 …
  no such artefacts"); source `research_gate0.md:314–315`.
- **The record says otherwise:**
  - the boot-3 report ("no colour flicker before the hand") concerns the
    Pi (`R0449…/gate4_target_boot3.md:45–49`, register row 254);
  - G4T-V1 concerns the Pi;
  - A1.6(2) asks for exactly this recollection;
  - `evidence_fsuae_2026-09-11.md:27–28` says it "remains open".
- **Repair:** delete the bullet, and let A1.6(2) carry it as pending.

### CONDITIONS

- **C-1 (B-iv; R0411 F-3).** A1.1 must cite
  `releases/R0411_Copper/docs/gate2_review_attempt1.md` F-3, the BLOCKING
  finding that ruled the halt an invented mechanism, and answer both of its
  arguments:
  - (a) node0057 says nothing about "only" (§3);
  - (b) the observable cost F-3 named. Under A1, **any** MOVE to a protected
    register truncates the list until a strobe or the VB, losing the rest
    of the frame's writes. State this in A1.5 as the consequence that
    stands or falls with H-1.
- **C-2 (weighting).**
  - Disposition node0050's "fetch continues sequentially until … strobe" at
    `:475`, and qualify "Nothing points the other way".
  - At `:468`, drop or source "hardware-calibrated", and state that the
    implementations' independence is not established (identical rule).
  - When FS-UAE is cited (per `0321e84d`), count it as WinUAE's core, not a
    third source.
- **C-3 (the admission).** State that this is the first use of emulator
  source as secondary evidence for chipset behaviour. Put the admission
  (WinUAE and vAmiga, hypothesis grade, never code donors, pinned
  revisions) to Francesco in A1.6. Today, A1 invokes "the Emu68 footing",
  which is CPU-scoped.
- **C-4 (SKIP).** A1.3 must state that in the model a satisfied SKIP over a
  protected MOVE never fetches it, so it does not halt, while all three
  secondary implementations halt (§5). Record the divergence as a
  consequence of D4's SKIP shape, with the same trigger. Pin it with a
  test.
- **C-5 (Amends / blast radius — sweep, do not enumerate).**
  - **The Amends list** must add D2 (`:114–119`, "no HALTED state at rev
    2"). `:422` says D1–D3 are unchanged, which is wrong for D2.
  - **ADR-0027's Consequences:** the §24.3 pre-first-VB bullet
    (`:315–320`). Kickstart 1.3 is exactly such a guest, at f109.
  - **Register rows:**
    - 161 (CC-17, now exercised);
    - 164 (SRC-2, which now decides halting);
    - 165 **and** 254 (both are titled "unbounded denial…"; disposition 254,
      the fired trigger, explicitly);
    - 252 (polled audio, "FIRED again (G3-F1)");
    - 253 and 266.
  - **Other ratified ADRs that A1.5 says are annotated**, but which are not
    listed:
    - ADR-0052 A1.6 (`0052:528–532`);
    - ADR-0056 Context (`:76–86`), D3 (`:226–228`), Alternatives (A)
      (`:600–603`) and (J) (`:629–631`), and A2.4(c) (`:1057–1059`).
- **C-6 (tests; executed, not predicted).**
  - Under A1.3, **four** `test_copper.c` assertions fail, not three: `:736`,
    `:772`, `:790` **and `:826`**. At `:826`, a MOVE to $040 without CDANG
    now halts.
  - **`test_denise_collisions.c` group 6 also fails.** Its positive control
    (`:1081`, ADR-0039 D5 obligation 6) relied on the list continuing past
    a MOVE to $00E.
  - The 16 other Copper-using suites I ran, `test_agnus_skeleton` among
    them, pass in both modes. `test_serial_uart` was not run (it needs a
    build define), so Gate 3's full `verify` remains owed.
  - Add these to A1.5 and to the release document's scope. Add tests for:
    - HALTED is off the bus (the CPU's exact even-slot count after the IR2
      slot);
    - a COPEN toggle keeps HALTED;
    - the VB reload clears HALTED with COPEN off;
    - a CPU *read* strobe resumes it;
    - C-4.
- **C-7 (acceptance item 2 must be readable).**
  - Define "state": the listed frames are reproduced by the tuple (COP2LC,
    COLOR00–03, BPLCON0, DMACON) at the frame's end. A histogram reading
    adds f18 and misses f115, f169 and f173.
  - Name the base commit on which f212 and 248 hold, and the rule if the
    base moves before Gate 4 (re-derive against the A1-off control at the
    same base).
  - Replace "pixel histogram identical" with pixel-identical, which I
    verified.
- **C-8 (R0454, Concurrent Release Protocol).** ADR-0056 D8.3 ("through
  Kickstart's Copper phase") and D8.4's derivation were pre-declared on
  CC-18's Copper-held phase. An A1 image removes that phase, so the reading
  passes vacuously (R0457's lesson).
  - The release document's Gate plan (`R0458_…md:76–77`, "in one sitting
    with R0454's A2 re-read") must declare the images: R0454's Kickstart
    reading on a pre-A1 image, and R0458's acceptance 4 on the A1 image.
  - Record that after R0458 the Kickstart stage no longer exercises long
    core waits.
- **C-9 (real-time rule).** Add the frozen R0375 measurement to Gate 4
  acceptance (expected within noise), per the standing
  every-component-release rule.

### MINOR

- **m-1** (`:492–493`): "or a Copper self-strobe" cannot exit a halt,
  because a halted Copper executes nothing. The exits are a CPU access and
  the VB reload.
- **m-2** (`:431–438`): "twice" leaves out a third bad pointer, COP2LC
  `$000` at f109. Say that the `$4C0` case alone carries the argument.
- **m-3:** Gate 3 notes: `am_ep_cop_class`, and the header and
  `cop_execute` comments (§5). A1.3 should say that HALTED is tested after
  the VB reload.
- **m-4:** in the research record:
  - its description of master's stop (`:297–299`) is imprecise (§4);
  - the §4.4 register row numbers are stale at current `main` (160, 154,
    243, 242 and 255 are now 162, 165, 254, 253 and 266);
  - node0036 and node0047 are not dispositioned.
- **m-5** (`:20`): the A1 PROPOSED clause precedes the base ratification in
  the same bullet. Separate them.

## Francesco's decisions

1. **Ratify A1 after rev 2 and its Gate 2 re-attempt.** H-1 is a convention
   on the admitted class plus emulator cross-checks, with a hardware
   trigger. It is not a fact.
2. **Admit WinUAE and vAmiga source code** as hypothesis-grade secondary
   cross-checks for chipset behaviour, on the Emu68 terms (never code
   donors, pinned revisions). This would be the first use (C-3).
3. **The strobe exit.** The recommendation is to keep A1.3 (a strobe or the
   VB resumes a halted Copper), with WinUAE 5.0.0's VB-only behaviour
   recorded as the dissent. The ROM cannot tell the two apart.
4. **Your recollection (A1.6(2)).** It is the only concrete instance of the
   admitted class on offer. "Grey, grey, white, the hand, no other colour"
   would corroborate. A recollection of green or bands on a real A500 would
   fire the trigger.

## Gate 2 verdict (recommendation for Francesco's approval)

**FAIL.**
- **Must change before re-attempt:** B-1, B-2 and B-3 (text only), and
  C-1 to C-9. C-5 to C-9 amend A1 and the release document's scope and
  acceptance, which are Gate 1 artifacts.
- **Can stand unchanged:** the root cause, the halt, and A1.3's mechanism
  are endorsed by independent reproduction.
- **Re-attempt:** a focused verification pass on rev 2 is enough.

*Scratch evidence, never committed, in
`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/`:
`g2r0458/` (the probe `g2probe.c`, the outputs `mode0.txt`, `mode1.txt` and
`mode2.txt`, `chk480.c`, the test runs `tbin/*.m[01].out`, the fetched
`w500.cpp`, `va_*.cpp`, and the flattened node texts) and `build-g2r0458/`.
The review's worktree was removed after use.*
