# R0469 — Gate 1 specification: two counters on a line that is already printed

**2026-09-17.** Written against `src/hal/rpi4/guest.c` and
`src/machine/am_chipset.c` at commit `56bb1c5c`, not against this release's own
prose. Gate 0's reasoning and its two withdrawn assumptions:
`docs/research_gate0.md`.

---

## 1. What changes

**One file:** `src/hal/rpi4/guest.c`, the Kickstart status line at `:885-905`.
Two fields are appended to the line it already prints. Nothing else changes —
no chipset code, no counter semantics, no reset behaviour, no new state.

**The counters are read, never written.** `dsk_overflows` and `dsk_underruns`
are maintained by `am_chipset.c` alone (`:3258`, `:5874`, reset `:741-742`) and
this release does not touch those sites.

## 2. Where, exactly

Immediately after the existing `max_step_cck` field and **before** the
`on_status` callback, so the two chipset figures sit with the other chipset
figures (`dmacon`, `bplcon0`, `color00`) rather than among the HAL-side ones the
callback appends:

```c
uart0_puts(" max_step_cck=");
put_dec_width(max_step_cck, 0);
/* R0469: the disk FIFO's two disclosures, C-F1 and C-F2 … */
uart0_puts(" dsk_overflows=");
<render>(m->chipset.dsk_overflows);
uart0_puts(" dsk_underruns=");
<render>(m->chipset.dsk_underruns);
if (on_status != NULL) {
```

`m->chipset` is read directly, which is the idiom this line already uses three
times. **ADR-0059 D3's "the status line is not split" is preserved**: the fields
go before the newline, on the same physical line.

## 3. How a ceiling renders — the one thing Gate 0 decided and Gate 1 spells

Both counters saturate at exactly **65535** (`am_chipset.c:3251`, `:5867`: the
increment runs only while the value is below `0xFFFF`), so a bare `65535` is
ambiguous between an exact count and a pinned one.

**The house already renders a distinguished value specially rather than
printing it bare**: `main.c:790-795` prints `min_fresh_segments=none` for its
`0xFFFFFFFF` sentinel. This release follows that precedent, with the difference
that here the value is real and merely pinned, so a word would lose it:

| value | printed |
|---|---|
| 0 … 65534 | the number, `put_dec_width(v, 0)` |
| **65535** | **`65535+`** |

The `+` is the whole convention: it reads as *"65535 or more"*, it cannot be
mistaken for a digit, and it survives a `grep` for the field name. **A renderer
that prints `65535` bare fails this specification even though the number is
right.**

## 4. Acceptance criteria

| # | criterion | how it is checked |
|---|---|---|
| **B1** *(revised at Gate 3)* | both fields are present in `guest.c`'s status line, in the order and position of §2, between `max_step_cck` and the `on_status` call | `tests/check_disk_disclosure_spelling.sh`, comment-blind, in the shape of `check_display_window_spelling.sh` |
| **B2** *(revised at Gate 3)* | each field's value is rendered by `put_dec_width`, so a value below the ceiling prints as a plain number | the same guard |
| **B3** *(revised at Gate 3)* | **each field is followed by its own `== 0xFFFFu` ceiling branch**, so the ceiling cannot print bare | the same guard — and the guard must FAIL if either branch is deleted, which is how it is shown to bite |

> **Why these three were rewritten, and what was rejected.** As first written they
> said *"a host Kickstart run's status line, read"* and *"a host case that forces
> the counter to `0xFFFF`"*. **`guest.c` is compiled in the cross target only**
> (`src/hal/rpi4/CMakeLists.txt:344`); the only files host targets take from
> `src/hal/rpi4/` are `am_storage_rpi4.c` for two storage suites. **No host run
> prints this line**, so all three named an instrument that does not exist, and
> Gate 3 halted rather than inventing one.
>
> **Lifting the renderer into a new host-compiled unit was rejected under §6.5:**
> it would add a build target and a translation unit for a two-line rendering
> rule. **The cross `verify` was rejected on evidence:** it runs
> `check_rpi4_boot_image.sh`, which is static — it disassembles and greps an ELF
> and never executes the line.
>
> **A source-level structural guard is what this repository already uses for
> exactly this case** — a property that no host test can reach and that would
> otherwise drift silently. There are thirteen such guards in `tests/`, and
> `check_display_window_spelling.sh` is the closest in kind: it polices printed
> output's spelling at the source, comment-blind, with each clause shown to bite.
| **B4** | the counters' own behaviour is unchanged | `am_chipset.c` untouched; `test_disk_controller_fifo`'s existing C-F1/C-F2 assertions still pass |
| **B5** *(struck at Gate 4)* | ~~`tools/check_rpi4_driver_syntax.sh` stays green — it names `guest.c`~~ | **VACUOUS AS WRITTEN AND REMOVED.** That script does **not** compile `guest.c`; its only mention of the name is a comment at `:51`, and its compiled list is `am_input_bridge.c`, `kbd_input.c`, `main.c` twice, `am_sd_rpi4.c`, `am_sha256.c` and the RP2040 sources. Running it green therefore says nothing whatever about this release — a criterion that cannot fail, ticked off as though it had passed. It was the third claim in this release written from a file's **name** rather than from the file, and the other two were withdrawn in prose while this one sat in the criteria table, which is the worse place: prose is read, tables are ticked. **What actually covers `guest.c` compiling is the cross build itself**, which is where the file lives (`src/hal/rpi4/CMakeLists.txt:344`) |
| **B6** | host `verify` green | `cmake --build build --target verify` |
| **B7** | **no new board sitting is consumed** | the fields are on a line every Kickstart capture already prints, so the next capture taken for any reason carries them |

**B3 is still the criterion that carries the release**, and the revision does not
soften it — it moves it from an instrument that does not exist to one that does.
Everything else is placement; B3 is the thing that makes the disclosure honest,
and it is the one a careless implementation gets wrong by printing the number and
stopping. **What changed is only how it is caught:** not by reading a rendered
line that no host run produces, but by requiring the ceiling branch to be present
beside each field in the source — and by requiring the guard to **fail when
either branch is deleted**, which is what stops this release from shipping a
check that cannot fail. That last clause is not decoration: R0468 froze three
hours earlier on exactly that lesson, and its own residual **R-TG1** records that
this repository has shipped two guards which could not fail before anyone
noticed.

## 5. Interpretations and residuals

| id | statement | class | owner / trigger |
|---|---|---|---|
| **I-DC1** | `65535+` means *"65535 or more"*, not *"65535 exactly"*. A reading at the ceiling bounds nothing above and must not be quoted as a count | interpretation | Platform Input; trigger: any analysis quoting a ceiling value as a figure |
| **I-DC2** | The counters are per-machine and reset with the chipset (`am_chipset.c:741-742`), so the printed value is *since the last chipset reset*, not since boot — the same discipline as the other chipset fields on this line | interpretation | Platform Input; trigger: a reader treating them as run totals |
| **R-DC1** | This release makes the counters **legible**; it does not make them **exercised**. Their trigger needs a DMACON suspend covering a disk slot at 76 CCK/word or slower, which no ordinary boot produces, so a board capture reading `0/0` is expected and proves only that the path was not stressed | residual | Platform Input; trigger: either counter above 0 on any capture — which is, finally, a thing a capture can say |

## 6. Gate 3 will need

- the two fields in `guest.c`, with the `65535+` renderer;
- a host case forcing the ceiling, for B3;
- B5 and B6 run and recorded.

**No ADR, no escalation, no board time of its own.** If Gate 3 finds the
renderer cannot be added without touching the counters or the line's structure,
it stops and says so rather than widening quietly.
