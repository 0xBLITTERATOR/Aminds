# R0415 — External Oracles Evaluation (Gate 0 only, R0396/R0404 shape)

**Commissioned by Francesco's prompt, 2026-08-28**, motivated by
R0414's lesson: chipset `verify` has no independent oracle. This is
a research pass — nothing decided, no repository code touched
(`git diff` on `src/`, `include/`, `tests/` empty). Both
repositories were CLONED and READ (DiagROMV2 in full at the source
level; vAmigaTS: full tree, README, Makefile, the CIA and Memory
families per-test, ministartup and test bodies verbatim) — not
their README summaries.

## DiagROMV2 (github.com/ChuckyGang/DiagROMV2, cloned @ HEAD)

**D1 — License, verbatim** (README.md §"License / Terms of Use"):
"You are free to use DiagROM however you want, including
commercially. You may not distribute modified versions. Only my
official releases are allowed." Plus: "The source code is provided
for reference only. It is not open for contributions." And, under
BUGREPORTS: **"NO Bugreports generated with any kind of AI!"**
→ Using the maintainer's OFFICIAL binary as an unmodified external
test artifact, fetched-not-committed and gitignored (the
SingleStepTests treatment), is compliant. Building from source for
private use is fine; DISTRIBUTING anything modified is not, and
Aminds never would.

**D2 — The baud question DISSOLVES (framing contradicted #1).**
DiagROM's 9600 8N1 is PAULA'S OWN SERIAL PORT — `srcs/asm/
earlystart.s:14 "INITBAUD: EQU 373 ; Init baudrate 9600"`, written
to SERPER $DFF032 (`srcs/c/initcode.c:211`), with a commented-out
115200 alternative (line 13) and a runtime-selectable table
(`srcs/c/amiga/amiga.c:170`). Aminds' UART0 at 115200 is the HOST
console — a different port on a different machine. For a virtual
Amiga there is nothing to reconcile: the model must implement
SERDAT/SERPER, and the modeled TX stream is bridged to the host
console at whatever rate the host likes. SERPER's value determines
in-machine timing only.

**D3 — The boot mechanism, and the R0362 comparison RETIRED
(framing contradicted #2).** DiagROM is a true ROM replacement:
`rom_base equ $f80000`, entered via the reset vector through the
overlay, and its own header comments state its assumptions — "NO
ram can be used. meaning NO variables. NO stack." It then: pokes
both CIAs ($BFExxx/$BFDxxx — ALL modeled at R0406, including
clearing OVL via $BFE001 bit 0), writes COLOR00 $DFF180 and POTGO
$DFF034 (currently unclaimed selects — swallowed harmlessly),
installs CPU trap vectors in chip RAM, and opens serial output.
Aminds does not need R0362's injection at all:
**`am_memory_load_rom` exists since R0355** and the reset-with-OVL
path since R0406. The ONE missing piece for DiagROM's early-start
serial dump is **SERDAT/SERPER/SERDATR (TX side)** — exactly the
Paula serial release already in the phase decomposition. (The
interactive menu additionally needs serial RX; the early dump is
TX-only.)

**D4 — What DiagROM tests, from its source** (`srcs/asm/`,
line counts as cloned): memtest.s (1943 — chip RAM patterns:
BUILT), irqcia.s (794 — CIA timers/interrupts: BUILT R0405-7),
audiotest.s (664 — audio channels: BUILT R0413), disktest.s
(1087 — disk DMA: NEXT release), autovec.s (interrupt vectors:
BUILT R0407), gfxtest.s (543) + copperlist.c + gfx.c (display:
Denise, UNBUILT), porttest/keyboardtest (CIA ports: partial —
SP/FLAG deferred), autoconfig.s (fast RAM: out of scope §12),
checksums/othertest (misc). The chip-detection code reads VPOSR
chip IDs (R0409's I-8 territory — a live consumer of that residual
would exist).

**D5 — First integration slice, proposed:** at the SERIAL release
(Paula phase item 3): implement SERDAT/SERPER TX; add a
host-bridge observable (the modeled TX byte stream); load the
OFFICIAL DiagROM binary via `am_memory_load_rom`; reset; capture
the early-start serial dump and compare against the same dump from
real hardware (Francesco's A500 or documented reference output).
Rough cost: the serial TX model is a small release in its own
right (already planned); the DiagROM harness on top is a
tools-level script plus one fetched-gitignored binary. This slice
exercises RESET, OVL, both CIAs, chip RAM, the vector table,
exceptions and serial — across everything built, against code
written by someone who never saw Aminds.

## vAmigaTS (github.com/dirkwhoffmann/vAmigaTS, cloned @ HEAD)

**V1 — License: NONE.** No LICENSE/COPYING file anywhere in the
repository (verified by full-tree find), no license statement in
README.md or the Makefile. Many tests are "modifications of the
Amiga example programs written by Alpine9000" (README), layering a
second rights question. **Blocking for anything beyond private,
non-redistributed evaluation.** Recommendation: Francesco contacts
Dirk Hoffmann personally (never an AI-drafted message).

**V2 — Kickstart dependence, per-family, from the sources.** The
suite ships SOURCES for nearly every test (CIA: 92 .s beside 93
ADFs; Memory: 15 .s beside 17 ADFs) — MORE extractable than the
prompt framed. But every inspected test uses StingRay's
"Non-System StartUp" ministartup.s, whose ENTRY calls exec —
`move.l $4.w,a6; jsr -552(a6) ; OpenLibrary()`, LoadView(),
WaitTOF(), Supervisor() — before taking the machine over. So
AS-SHIPPED, every test (CIA and Memory alike) requires a booted
Kickstart; the ADF is the delivery vehicle and the bootblock the
entry. EXTRACTION is real but per-test work: replace ministartup
with an Aminds-side stub (R0362's injection already provides a
bare machine in supervisor state — the stub is small), assemble
the body (vasm-style syntax, includes present in `include/`),
inject. The test BODIES are pure hardware pokes (CIA registers,
INTENA, DMACON — verified in todbug1.s and byteacc1.s).

**V3 — The verdict mechanism: screen images, essentially always.**
Every inspected test carries reference JPG/TIFF images captured on
real machines (per-model: A500_ECS, A500_plus…), and the harness
diffs screenshots (imagemagick). NO serial/debug-output tests
found in CIA or Memory. One genuine pre-Denise observable exists:
several tests signal phase/verdict through COLOR00 write SEQUENCES
(todbug1.s flashes distinct colors per phase) — register-trace
assertable in Aminds today, WITHOUT video. That covers pass/fail
for a subset; the image comparison itself needs Denise + display
output.

**V4 — Earliest usefulness, honest:** as-shipped harness →
**Historical Boot + Denise + disk** (all three). Extracted-body
path → earlier for selected CIA/TOD/Memory tests with
COLOR00-sequence verdicts, at per-test porting cost, ONLY once the
license is cleared. Not a near-term oracle either way.

## Cross-cutting

**X1 — Order and triggers (verified, and the framing's ordering
CONFIRMED with sharper triggers):** DiagROM first — trigger: the
SERIAL release (not "sometime near-term"); it becomes that
release's external acceptance oracle and then grows with each
component (disk → disktest.s, Denise → gfxtest.s). vAmigaTS
second — trigger: license clearance by Francesco personally, then
selected extractions post-serial; the full harness at Historical
Boot + Denise. **Adoption shape for both: the SingleStepTests
precedent** — fetched by a tools script, gitignored, never
committed, never modified; nothing about either candidate needs a
different shape (DiagROM's no-modified-distribution term makes the
never-committed shape mandatory, not just customary).

**The AI-authorship boundary, operational note for the record:**
if any Aminds work ever surfaces what looks like a DiagROM defect,
it is FRANCESCO'S to report, personally, never drafted or pasted
from an AI session — the maintainer's terms are explicit ("NO
Bugreports generated with any kind of AI!"). The same courtesy
governs any vAmigaTS/Hoffmann contact.

## Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| D1 | DiagROM license compliance confirmed | DONE | README license section quoted verbatim above; official-binary-fetched-gitignored = the SingleStepTests shape | license text changes upstream; owner: Francesco |
| D2 | Baud/boot gap analyzed | DONE | The mismatch DISSOLVES: 9600 is Paula's SERPER ($DFF032, INITBAUD=373 in earlystart.s/initcode.c), not the host UART | — |
| D3 | Test content mapped | DONE | srcs/asm inventory with line counts; built (mem/CIA/irq/audio/autovec) vs next (disk) vs unbuilt (gfx/Denise) vs out-of-scope (autoconfig) | new DiagROM releases; owner: the milestone release flow |
| D4 | First integration scope | DONE | The serial-release slice: SERDAT/SERPER TX + load_rom + early-dump capture; costs itemized | the serial release's own Gate 0; owner: flow |
| V1 | vAmigaTS license located | DONE (finding: ABSENT) | full-tree find: no LICENSE anywhere; Alpine9000 layer noted; blocking beyond private evaluation | Francesco contacts Hoffmann personally |
| V2 | CIA/Memory Kickstart independence | DONE | per-family from sources: ALL use exec-calling ministartup as shipped; bodies pure hardware; extraction = per-test stub replacement (sources present: CIA 92/93, Memory 15/17) | the extraction attempt itself; owner: flow |
| V3 | Reference-comparison mechanism | DONE | screen-image (JPG/TIFF per machine model) for everything inspected; COLOR00-sequence sub-observable named as the one pre-Denise path | — |
| V4 | Earliest usefulness | DONE | as-shipped: Historical Boot + Denise + disk; extracted: post-serial, per-test, license-gated | license clearance; owner: Francesco |
| X1 | Order/triggers verified | DONE | DiagROM at the SERIAL release (sharpened from "near-term"); vAmigaTS license-gated then staged; both in the SingleStepTests adoption shape | — |
