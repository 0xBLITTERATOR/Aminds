# R0469 — Gate 0: where the two counters go, and what a ceiling looks like

**2026-09-17.** Opus, as configured for this session; no subagent — the whole
question is four reads of the code and the guards. Every statement below was
read out of the source at `b94ce182`, and two of them **contradict what this
release's own opening document said**, which is recorded here rather than
smoothed over.

---

## 1. Which line — answered: `guest.c`, beside the chipset fields already there

The Kickstart status line is assembled in **`src/hal/rpi4/guest.c:885-905`**, not
in `main.c` as I first assumed. It already reads chipset state directly:

```c
uart0_puts(" dmacon=$");   ks_put_hex(m->chipset.dmacon, 4);
uart0_puts(" bplcon0=$");  ks_put_hex(m->chipset.bplcon0, 4);
uart0_puts(" color00=$");  ks_put_hex(m->chipset.den_color[0], 4);
```

So `m->chipset.dsk_overflows` is reachable **by the idiom already in use on this
very line** — no accessor to invent, no new coupling.

**The alternative was examined and rejected on evidence.** `main.c`'s
`ks_on_status` callback is invoked *inside* this line, before its newline, and
already appends `fifo_empty_drains=`, `max_drain_gap_us=`, `throttled=` and
`temp_mC=`. It would therefore have worked. But **`main.c` reads no `m->chipset`
field today** — the three matches for `chipset.` in that file are all comments —
so putting the two counters there would make `main.c` reach into chipset state
for the first time, with no precedent to follow. `tests/check_bus_discipline.sh`
does not name `main.c`, so nothing forbids it; that is an argument for *not*
being the release that starts the practice, rather than one for starting it.

## 2. Ceiling or count — answered: the maximum attainable is exactly 65535

Both increments are guarded, and the guard is what creates the ambiguity:

```c
} else if (chipset->dsk_overflows < 0xFFFFu) {   /* am_chipset.c:3251 */
    chipset->dsk_overflows++;
...
} else if (chipset->dsk_lencnt > 0u
           && chipset->dsk_underruns < 0xFFFFu) { /* am_chipset.c:5867 */
    chipset->dsk_underruns++;
```

The increment runs only while the value is **below** `0xFFFF`, so the largest
value either counter can ever hold is exactly **65535** — and a printed 65535
therefore means *"65535 or more"*. **A reader cannot tell a pinned counter from
an exact one**, which is precisely the class of ambiguity this release exists to
remove, so the line must render saturation visibly rather than leave it to be
inferred. Gate 1 specifies the spelling; what Gate 0 fixes is that **65535 is a
distinguished value, not an ordinary one**.

Both comments in the code already call the counters *"DISCLOSED and
SATURATING"*, so the property is stated in the model and only missing from the
output.

## 3. What this change touches — and two constraints, one of which I invented

| | |
|---|---|
| **D4.6's residual does NOT fire** | its trigger is *"any change to `guest.c`'s **compose/shutdown pattern**"* — the pattern, not the file. Two printed fields inside the run loop touch neither compose nor shutdown. Checked against the register's literal wording rather than remembered |
| **The spelling check does NOT pin this line** | `tools/check_r0463_line_spelling.sh` pins the `[R0463] storage:` lines and the driver's code names; it does not mention this status line, `guest.c`, `ratio=` or `max_step_cck=`. **The release document claimed it did, and that claim was invented, not read** (§6.4). Corrected in that document at this Gate |
| **The "one real constraint" was ALSO invented — withdrawn at Gate 3, 2026-09-17** | This row said `guest.c` is named by `tools/check_rpi4_driver_syntax.sh` and must stay green. **It is not.** That script's only mention of `guest.c` is in a comment at `:51`; its compiled list is `am_input_bridge.c`, `kbd_input.c`, `main.c` (twice), `am_sd_rpi4.c`, `am_sha256.c` and the RP2040 sources. I had grepped the filename, found a hit, and written "names `guest.c`" without checking whether the hit was code or prose — **the same mistake, in the same Gate, as the spelling-check constraint this record already withdrew one section above**. Two invented constraints in one release: the pattern is grepping for a name and reporting the match as a fact |
| **What actually constrains it** | `guest.c` is compiled in the **cross target only** (`src/hal/rpi4/CMakeLists.txt:344`) and in no host target. That is a far stronger constraint than the one I invented, and it invalidates this release's Gate 1 acceptance criteria B1–B3, which name "a host Kickstart run's status line". See the Gate 3 note |

## 4. What Gate 0 concludes

- **No ADR.** The counters, their meaning, their saturation and their triggers
  are already ratified (C-F1, C-F2, R0464). This release changes only whether a
  human can read them.
- **No new architecture, no new machine state, no escalation.**
- **No board sitting of its own**, which is the point: the fields land on a line
  that is already printed in every Kickstart capture, so the next capture taken
  for any reason carries the evidence.
- **The bar in the release document stands**, with one clause now measurable
  rather than aspirational: *a saturated value is distinguishable from a real
  one* means **65535 must not print as a bare `65535`**.

## 5. An honest note on this Gate's own method

Two assumptions I carried into it were wrong — that the status line lived in
`main.c`, and that a spelling check pinned it — and both were caught by looking
rather than by reasoning. The second had already been written into a committed
release document. That is the third time in two days that a claim written from
memory rather than from the file has had to be withdrawn, and it is the reason
this record cites a file and line for every load-bearing statement above.
