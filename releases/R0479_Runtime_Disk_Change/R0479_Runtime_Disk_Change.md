# R0479 — Changing the diskette while the machine runs

**FROZEN 2026-09-21 — Gate 5.** ADR-0059 Amendment A2 **ratified by Francesco**
the same day, and the gesture **ran on the board**: Ctrl + Left-Amiga + Left-Alt
carried the machine from Workbench to Capricorn One without a power cycle, which
is how R0476's demo was reached at all. Workbench's own *"key 880 checksum
error"* on the swap was the proof the guest saw the new medium — verified on the
image, `type=202115593` against the control's `type=2`.

**One residual is discharged and one is not.** The write-back the swap performs
hit the guards of A2 decision 5 and printed `refused not-due`; that is fixed and
host-tested, but has not run on the card (**A2-W2**). The swap itself, the
catalogue, the cycling and the `._` skipping all worked.

**OPENED and IMPLEMENTED 2026-09-21** under Manifest §28.3, on **R-DS1**, at
Francesco's instruction (*"posticipiamo la sessione su RPI4. Lavoriamo sulla
R-DS1"*). Owner: the boot/storage path. **Buildable and testable entirely on
the host**, which is why it was the right thing to take while the board is out
of reach.

## Gate 0: the machine side was already complete, and it had already decided the order

`am_drive_insert` **refuses over a present medium**, and says why in its own
comment:

> a swap is always **eject → load → insert**, so that the outgoing diskette's
> pending track is decoded into the image the caller is about to write back

And `chng` stays set until a step pulse, per AHRM node018F Table 8-5. **So
nothing in `src/machine/` changes** — the same shape as R0475.

**That ordering is load-bearing and it is the one way this release could lose a
write.** The eject is what decodes a dirty track into the medium's bytes;
writing the card *before* ejecting would write the image **without the guest's
last track**. Francesco's persistence requirement is not negotiable, so the
order is normative and commented as such.

## The gesture, DECLARED

> **Ctrl + Left-Amiga + Left-Alt → the next diskette in the catalogue.**

A **Platform Input convention, not machine behaviour**, and recorded as such.

- **Those three raw codes are ones this project has already sourced and uses** —
  `$63`, `$66`, `$64` in the firmware's own keymap — so the gesture needs no key
  code the repository cannot account for. (The AHRM's keycode table is a
  physical matrix, not a hex list; picking keys the project had already
  established avoided sourcing work that would have bought nothing.)
- **Deliberately distinct from the reset trio** (Ctrl + Left-Amiga +
  Right-Amiga), and one gesture family with it rather than a second.
- **The keys are NOT swallowed.** The guest sees them exactly as typed, because
  a real A500 has no host hotkeys at all — forwarding is the more faithful
  option and it costs nothing. The guest is also served *first*, so a bug in the
  watcher can never cost a keystroke.

**Owner: Francesco, reversible with one word.** Direct slot selection
(Ctrl+Amiga+F1…F10) is the obvious refinement and would need the AHRM's keycode
table read properly; it is registered rather than guessed at.

## What was built

| unit | what it does | tested |
|---|---|---|
| `am_disk_select.{h,c}` | **the DECISION**: watches the event stream, holds the catalogue, answers "insert entry N". No MMIO, no I/O, no allocation | **host, 15 assertions** — it compiles twice, exactly as R0463 host-tests `am_storage_rpi4.c` |
| `am_storage_list_each` | the **same** directory walk as the boot listing, with a per-entry callback | existing storage host tests still green, proving the listing is unchanged |
| `kbd_input.c` | feeds the watcher, guest first | structural guard |
| `ks_disk_swap` in `main.c` | **the ACTION**: eject → write-back → load → insert → `gov_prime()` | structural guard |

**The catalogue is built from the walk that prints the listing**, so what a
capture shows and what the gesture cycles through cannot disagree. A second walk
would have drifted from the first.

**macOS resource forks are skipped.** Francesco's own card carries
`._Wb13_1.adf` and `._demo_Wb13_1.adf` at 4,096 bytes; they end in `.adf` and
are not diskettes, so a gesture that cycled onto one would eject a working disk
to load 4 KB of metadata. That is **R-DS2**, discharged here.

## The hazards the tests cover, rather than the happy path

- **A held combination fires ONCE.** Fifty repeats of the completing key fire
  nothing. Without that, a held gesture would eject and reload the whole
  catalogue in under a second, **with a write-back each time**.
- **A keyboard detached mid-gesture releases all three modifiers.** Without it,
  two would stay latched for ever and the next single Left-Alt would eject the
  diskette.
- **One diskette refuses the request** rather than paying an eject and a
  write-back to arrive where it already is.
- **A name too long is refused, never truncated** — a truncated name names a
  file that does not exist, and the failure would read as a broken card. (The
  same lesson R0477 learned one layer down, in the same week.)
- **A refused load leaves the drive EMPTY**, not holding the zeroed image
  I-SD11 guarantees — which would look to the guest like a formatted blank.

## Evidence

| criterion | result |
|---|---|
| host `verify` | **rc=0, 29,533 `[PASS]`, 0 `[FAIL]`** — the **+15** over 29,518 is exactly the new test's own assertions |
| cross build | **rc=0**, `kernel8.img` **887,212 bytes** |
| cross `verify` | **rc=0, 40 `[PASS]`** |
| the unit compiles for both targets | host `-Wall -Wextra -Werror` clean; cross `-ffreestanding -nostdlib` clean |
| **the cross-link trap bit, and was meant to** | the first cross build **failed to link**: the unit was registered in the host test only. That is R0471's exact failure, and the trigger recorded then — *build BOTH targets* — is what caught it |

## Two things that are Francesco's

**1. ADR-0059 D3 is WIDENED, and the important half of that was missed at
first.** I described it to Francesco as *"a second write-back site"*. True, and
the lesser half. **What R0479 really adds is a THIRD STOP POINT, at a moment the
user chooses** — and D3's substantive guarantee is:

> *"The window **[prime, t = 60 s] never contains a stop**."*

D3 could promise that because both stops it knew of are at fixed points: the
load runs before `gov_prime`, the write-back only from t = 65 s. That window is
where **ADR-0056 D8 measures audio delivery**. `ks_field` runs from the first
field, so a disk change in the first minute lands inside it — and the D8 block
would have reported contaminated numbers **as though they were clean**.

**Found while writing the explanation Francesco asked for, not before**, which
is the honest provenance, and is exactly why an explanation is owed WITH a
ratification rather than after it.

**Repaired without refusing the swap.** Refusing it in that window was rejected:
a demo that wants disk 2 in its first minute must be able to have it. Instead
the window is anchored where D3 anchors it — at the prime — closed where the D8
block is emitted, and a swap inside it is **counted**. The block then prints:

```
D8 CONTAMINATED: 1 disk change(s) stopped the card inside [prime, t=60s],
which ADR-0059 D3 guarantees is stop-free - THIS READING IS NOT COMPARABLE
WITH ONE TAKEN WITHOUT A SWAP.
```

`d8.valid` was deliberately NOT touched: D3 lists it among the things a stop's
resume does not reset, and it belongs to another release's instrument.

**The structural guard was TIGHTENED rather than loosened** — it names both
write-back sites, so a third still fails. **What Francesco ratifies is the third
stop point**, not merely a second write-back.

**2. It has never run on hardware.** Everything above is host evidence and
structural. The gesture, the swap and the write-back meet a real SD card for the
first time at his next sitting.

## Register

| id | item | owner / trigger |
|---|---|---|
| **R-DS3** | **Direct slot selection is not implemented** — only cycling. With many diskettes on the card, reaching the tenth takes nine gestures | Francesco; trigger: a card with enough images that cycling is tiresome. Needs the AHRM keycode table read properly for F1–F10 |
| **R-DS6** | **A disk change makes the sound go flat for about two seconds.** Convention C-SW2 (ADR-0059 D3): after a stop the audio queue is not re-primed and refills only at the elastic controller's ±2 % reach, taking about 2 s, during which *"the pitch is low by up to 2 %"*. Derived from the ratified convention, not measured here | recorded; trigger: Francesco judging it unacceptable on the board, which would make the swap a re-prime case |
| **R-DS4** | **The swap stops the machine** for an eject, a possible write-back and a load — hundreds of milliseconds at least. `gov_prime()` re-anchors afterwards, as ADR-0059 D3's own stop does, so the loop does not then free-run; but the guest loses that wall time | recorded, no action; trigger: a guest that measures real time across a swap |
| **R-DS5** | **No bare-metal evidence at all.** Host and structural only | Francesco; trigger: his next sitting |
