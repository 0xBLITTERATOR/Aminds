# R0424 keymap — Gate 0 cross-check (HID usage → Amiga raw code)

**Date:** 2026-09-02. **Files:** `firmware/rp2040/{include/am_keymap.h,
src/am_keymap.c, tests/test_am_keymap.c}`, supplied by Francesco and
landed this date. **As-supplied provenance:** `tests/host/*.as_supplied.*`.

## Why this record exists

The keymap was an *unmet dependency* at R0424's original Gate 0 (the
plan intended R-d to "reuse `am_keymap.*` wholesale," but no such file
had ever been supplied). When Francesco supplied it, the Gate 2 review
(Condition 1) correctly required that a ~100-entry table be given its
own Gate 0 cross-check against ground truth rather than trusted on a
spot-check. This is that record, run under the two-family source
discipline (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`).

## Source of truth

The file cites the **Amiga ROM Kernel Reference Manual, Keymap
Library, "Keyboard Layout" raw key code table** — an Authorized
Technical Ground Truth (Manifest §4.3.1). The cross-check corpus
available locally is the **AHRM** (chapter 8 keyboard nodes and
Appendix G/F). The two are the same canonical raw-keycode assignment.

## Family A — completeness sweep (every text-reachable code dispositioned)

Text-form raw-code assignments were swept across every keyboard node
(node0172–017B Appendix G, node0197–019E chapter 8) with
`LC_ALL=C /bin/grep` over tag-stripped, newline-flattened text.

| AHRM node | Range (text) | Disposition vs keymap |
|-----------|--------------|-----------------------|
| node019B | 0x40–0x5F | **MATCH.** Space 40, Backspace 41, Tab 42, KP-Enter 43, Return 44, Esc 45, Delete 46, KP-minus 4A, cursor up/down/right/left 4C/4D/4E/4F, F1–F10 50–59, KP left/right paren 5A/5B (no USB key → unmapped, correct), KP / * + 5C/5D/5E, Help 5F. |
| node019C | 0x60–0x67 | **MATCH.** LShift 60, RShift 61, Caps 62, Control 63, LAlt 64, RAlt 65, LAmiga 66, RAmiga 67 — the `AM_MOD_*` set and `am_keymap_modifier()` order both agree; also matches R0419's own Gate 0. |
| node017A | $2B, $30 | **MATCH.** The two ISO-only keys cut from the Return / left-Shift keys — the keymap's `k_iso_only` maps HID 0x32→0x2B and HID 0x64→0x30. |
| node017B / node019D | 0x78, 0xF9–0xFF | **Correctly ABSENT from the positional table.** These are keyboard→Amiga *special* codes (reset warning, lost-sync, buffer overflow, self-test, power-up stream). They are model/protocol-generated, never HID-position mappings; `am_keymap.h` carries them as named constants for reference but the table never emits them (ADR-0034 D2/D5). |

## Family B — the one range the AHRM text cannot reach

| AHRM node | Range | Disposition |
|-----------|-------|-------------|
| node019A | 0x00–0x3F | **FIGURE-ONLY.** The letters, digit row, base punctuation and base numpad live only in the keyboard figure (node019A carries no text — protocol rule **A-iv-quater**). The whole-corpus text sweep for a 0x00–0x3F keyboard assignment returns only unrelated register-bit tables (ADKCON etc.), confirming the absence is real, not a missed node. |

### How the 0x00–0x3F block is verified instead

1. **Cited source.** The block comes from the RKRM Keymap Library raw
   key code table (§4.3.1) — authoritative, but no local RKRM copy
   exists to sweep, and the AHRM equivalent is the figure.
2. **Structural invariants (enforced by `test_am_keymap`).** No two HID
   positions map to the same Amiga code (`am_keymap_validate`); every
   code is 7-bit; the home row A–L = 0x20–0x28 and ';' = 0x29 (the
   classic Phase-3 off-by-one guard); grave = 0x00 (so the sentinel is
   0xFF, not 0); the scattered numpad does not collide with the bracket
   or letter keys.
3. **Range consistency.** The block is internally consistent with the
   text-verified 0x40–0x67 ranges (no overlap, no gap misuse).

## The one entry that is NOT AHRM-derived (2026-09-03)

`{0x65, AM_MOD_RAMIGA}` — the HID Application/Menu key mapped to the
Amiga's Right Amiga position — traces to **no** ground-truth node, and
must not be read as if it did. The A500 has no Menu key. The entry is
an **adapter accommodation for a PC form factor**, added after
on-device validation found the Ctrl-Amiga-Amiga reset combo physically
unreachable on a keyboard with no right Windows key (HID modifier bit 7
never set). Its justification is reachability, not fidelity: the Menu
key is the only key in that keyboard block with no Amiga equivalent —
AltGr *is* the Amiga's Right Alt 0x65, and Fn never reaches the host —
and nothing downstream of the table can tell which physical key
produced 0x67. The AHRM-derived RGUI → 0x67 mapping is unchanged and
still applies to keyboards that have the key.

## Residual (owner + reopening trigger)

- **R0424-KM-1 — 0x00–0x3F absolute values unverified against a text
  ground truth.** Owner: **Francesco.** Trigger: verify the letter/
  digit/punctuation/base-numpad codes against the AHRM figure node019A
  (visually) or the RKRM Keymap Library table, either at release review
  or during the on-device USB validation (a wrong entry there manifests
  as one key producing the wrong character and is caught immediately).
  Until then the block stands on its cited source + the structural
  invariants above.
- **R0424-KM-2 — the Right Amiga alias is not folded.** Owner:
  **Francesco.** HID modifier bit 7 and the Menu key both produce 0x67
  through different halves of the boot report, and `am_hid_report.c`
  diffs the two independently. Trigger: reopen if a keyboard carrying
  both keys is used and a stray Right Amiga BREAK is observed. See the
  release document for why the fold was declined.

## Interface surface introduced with the landing (documented, not silent)

The supplied file does **not** implement the seam R-d had guessed
(`am_keymap_hid_to_amiga`); it exposes `am_keymap_build(map, variant)` +
`am_keymap_modifier(bit)` + `am_keymap_validate(map)`. Landing it added
two pieces of surface beyond R-d's original spec, recorded here:

- **ANSI/ISO form-factor variant.** `am_keymap_build` takes a variant;
  ISO adds exactly the two national keys (0x2B, 0x30). `main.c` selects
  `AM_KEYMAP_ISO` by default (`KBD_FORM_FACTOR`), a documented choice —
  the *language* layout is still the Amiga's own keymap.library job
  downstream, per the file's design note.
- **Modifier-byte path.** HID keeps modifiers in a separate bitfield;
  `main.c` routes each changed bit through `am_keymap_modifier()` and
  de-duplicates HID bit-4 (Right-Ctrl) onto the Amiga's single Ctrl.

## Conditions applied (Gate 2 R0424)

- **Condition 1 boundary issues:** the duplicate qualifier-code
  definitions (§16.3) are reconciled — `am_kbd_state.h` now aliases
  `am_keymap.h`'s codes instead of redefining the literals; `am_keymap.c`
  is added to `tools/check_rpi4_driver_syntax.sh` (freestanding gate).
- The scoping question (keymap as R0424 scope vs its own release) is
  Francesco's, carried to his approval.
