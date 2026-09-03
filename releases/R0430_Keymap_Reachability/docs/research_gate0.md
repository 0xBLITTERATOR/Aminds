# R0430 — Gate 0 research record

**Model/effort configured for this step:** the session model in force
(Opus, effort max per `~/.claude/settings.json`); this repository's
`.claude/settings.json` carries no model pin. Recorded per the Gate
Model Policy's no-silent-escalation rule (rule 14). This is a
proven-pattern corrective — no new architecture, no new CPU state — so
no escalation was triggered; the session model is simply the one that
was already running.

## What this release must source, and what it must not pretend to

Two halves, and they are NOT the same kind of claim.

**Half A — the Amiga side: ground truth, already established.** The
three key codes at issue are AHRM/RKRM raw key codes:

| code | key | source |
|---|---|---|
| `0x5F` | HELP | node019B, the 0x40–0x5F block — text-verified at R0424's Gate 0 cross-check (`releases/R0424_RP2040_Firmware/docs/keymap_gate0_crosscheck.md`) |
| `0x5A` | numpad `(` | node019B, same block, same cross-check |
| `0x5B` | numpad `)` | node019B, same block, same cross-check |

Nothing here is re-derived or re-guessed: the values were swept and
matched at R0424 and are unchanged. This release does not touch what
these codes ARE.

**Half B — the PC side: no ground truth exists, and none is invented.**
Which key on a *PC* keyboard should produce an Amiga key that has no PC
counterpart is not a question the AHRM, the RKRM or the MC68000 manual
answers, and it never will: the A500 has no End key and the PC has no
HELP key. It is an adapter decision, in the same category as the packet
framing (`packet_contract_rp2040_pi.md`, "[G0]-free — our invention").
It is therefore made by **Francesco**, explicitly, and recorded as his
(Gate 1), not dressed up as fidelity. Per the No Fabricated Knowledge
principle (§6.4), the wrong move here would have been to cite a
convention from some other emulator as if it were ground truth.

## The evidence this release actually rests on

An audit of the shipped table against the A500 key set, run over the
built map rather than read off the source:

- **A500 codes with no HID source at all:** `0x5A` (KP `(`), `0x5B`
  (KP `)`). The PC numpad's top row is NumLock / `*` `-` where the
  Amiga's is `(` `)` `/` `*`; the two parentheses have no PC position
  and were simply absent.
- **A500 codes mapped only from a HID usage no PC keyboard sends:**
  `0x5F` HELP, from HID usage `0x75`. That usage IS named "Keyboard
  Help" in the HID usage page, which is exactly why the entry looked
  correct; no PC keyboard has the key, and none sends it.
- **Already repaired at R0424, same class:** `0x67` Right Amiga,
  reachable only from HID modifier bit 7 (Right GUI) — absent on the
  validation keyboard, which put AltGr, Fn, Menu, Ctrl right of the
  space bar. Found on hardware, not by the suite.

## The finding that motivates the invariant

All three defects share one shape: **the table was checked for saying
the right thing, never for being typable.** Every existing assertion in
`test_am_keymap` compares entries against the AHRM; not one asked
whether a physical key can reach the entry. A name-matching HID usage
that no keyboard has (`0x75`) passes every one of them.

That is why this release's real deliverable is not three table entries
but the **reachability invariant** (Gate 1 spec), which fails when any
A500 key loses its PC source — including via a modifier bit that a
large class of PC keyboards does not carry.
