# R0479 — Changing the diskette while the machine runs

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

**1. ADR-0059 D3 is WIDENED, and it is not slipped through.** That decision put
the write-back *"only in `ks_on_status`"*. A swap must write the outgoing image
back or the guest's writes are lost, so there is now a second site,
`ks_disk_swap`. **The structural guard was TIGHTENED rather than loosened** — it
now names both sites, so a third still fails — but the widening itself is a
§6.3 change to a ratified decision and is his to ratify.

**2. It has never run on hardware.** Everything above is host evidence and
structural. The gesture, the swap and the write-back meet a real SD card for the
first time at his next sitting.

## Register

| id | item | owner / trigger |
|---|---|---|
| **R-DS3** | **Direct slot selection is not implemented** — only cycling. With many diskettes on the card, reaching the tenth takes nine gestures | Francesco; trigger: a card with enough images that cycling is tiresome. Needs the AHRM keycode table read properly for F1–F10 |
| **R-DS4** | **The swap stops the machine** for an eject, a possible write-back and a load — hundreds of milliseconds at least. `gov_prime()` re-anchors afterwards, as ADR-0059 D3's own stop does, so the loop does not then free-run; but the guest loses that wall time | recorded, no action; trigger: a guest that measures real time across a swap |
| **R-DS5** | **No bare-metal evidence at all.** Host and structural only | Francesco; trigger: his next sitting |
