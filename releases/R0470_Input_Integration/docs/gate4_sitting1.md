# R0470 — Gate 4, first sitting: no characters, and no way to know why

**2026-09-18.** Run by Francesco on the physical Raspberry Pi 4, image
`r0470-kbd`, prepared diskette on the card. Capture:
`uart_sitting1_r0470-kbd.txt`. **Outcome: he typed and nothing appeared.**

He wrote: *"forse ho sbagliato il cablaggio."* **The honest answer is that this
sitting cannot tell**, and that is a defect in the validation plan I wrote, not
in his cabling.

---

## 1. What the sitting proved, and it is most of the chain

- **The prepared diskette works on hardware.** The guest reached
  `AMINDS R0470 keyboard sitting - type here, characters should appear.` and a
  live `1>` prompt, photographed. The startup-sequence replacement, the absent
  `EndCLI`, the clean medium — all confirmed on the board, and the question
  Francesco raised beforehand (*the original Wb13 has no prompt*) was right and
  is now settled in the plan.
- **R0469's fields had their first board sighting**: every status line carries
  `dsk_overflows=0 dsk_underruns=0`. The release that made those counters
  legible works on the hardware it was written for — eleven hours after it
  froze.
- **The machine is healthy for 130 s**: `ratio=100` throughout, no throttling,
  R0375 at 3.19×, the Kickstart D8 window at 0 / 0 / 3, the load clean at
  `stop=809994us`.

## 2. What it could not prove, and why

The keyboard bridge's counters — `present`, `bad_sync`, `bad_frame`,
`seq_gaps` — **existed and were not printed**. The only code printing them is
the R0422 bring-up stage at the **end** of `kernel_main`, and a Kickstart run
never reaches it because `guest_run_kickstart` does not return.

So the capture cannot separate two very different worlds:

| | |
|---|---|
| **no byte ever arrived** | the wire, the RP2040's power or firmware, the baud rate — **not this release at all** |
| **bytes arrived and the guest never saw them** | the binding, the poll, the tick — **mine** |

**The plan made it worse by naming a counter that does not exist here.** Its
outcome table said *"nothing appears, and the status lines show `events=`
moving"* — `events=` is the R0422 stage's, printed only on the standard image.
I had even written, two sections earlier, that the stage is never reached in a
Kickstart run, and then built the diagnosis on it anyway. **A sitting that
cannot diagnose itself spends a board session to learn nothing**, and board
sessions are the scarcest resource this project has.

## 3. The repair, made the same morning

`ks_on_status` now appends to every Kickstart status line:

```
kbd_present=<true|false> kbd_bad_sync=<n> kbd_bad_frame=<n> kbd_seq_gaps=<n>
```

read through **`kbd_input_bridge()`** — the bridge the Kickstart poll actually
feeds. **Not `main.c`'s own `g_kbd_bridge`**, which belongs to the R0422 stage
and is fed by nothing on this path: printing that one would have added four
fields that are zero by construction, a diagnostic that cannot diagnose. *(I
started to do exactly that, and caught it before writing the print by checking
which bridge `kbd_input_poll` feeds.)*

**`bad_version` is deliberately not printed.** ADR-0034 records that it can
never move in v1 — the version nibble and the frame marker are the same byte, so
a wrong version is rejected as `bad_sync` at the marker. A field that cannot
change says nothing.

**A third defect of my own, found on the way:** the header I created at Gate 3
declared only `kbd_input_init` and `kbd_input_poll`. `kbd_input.c` had exposed
`kbd_input_bridge()` all along — I wrote the header from the two functions
`main.c` happened to need, without reading the rest of the file. Same family as
the rest: **a claim about a file made without reading it**, inside the release
whose own Gate 0 record warns about that.

## 4. Evidence for the repair

| what | result |
|---|---|
| cross build | **rc=0**, `kernel8.img` produced |
| host `verify` | **rc=0, 29,386 `[PASS]`, 0 `[FAIL]`** — two more than the 29,384 before, exactly the two clauses added to the guard, so the extension is *running* |
| the guard | **ten clauses, all passing** on the healthy tree |
| the new clauses **shown to bite** | **2 / 2**: a diagnostic field dropped → the print clause fails; the read re-pointed at `g_kbd_bridge` → the source clause fails |
| the second sitting's image | **`r0470-kbd2`**, verified: the string is in the ELF and `r0470-kbd` is gone |

**Why the image was renamed.** The first sitting's capture is in the record under
`r0470-kbd`, and this is a different image — it carries a diagnostic the first
one lacked. Two images answering to one banner is what the image-name rule
exists to prevent.

## 5. What the second sitting will decide

It is still Francesco's alone, and now it answers the question in its first five
seconds rather than at the end:

- **all four fields at `false` / 0 / 0 / 0** → no byte reached the Pi: the wire,
  the RP2040, the pins. **Check the cabling** — and this release is not implicated;
- **`kbd_bad_sync` climbing** → bytes are arriving and none of them frames:
  baud rate, wrong pin, floating line. Still the wire, but a *live* wire;
- **`kbd_present=true` and nothing on screen** → the bridge decodes whole
  packets and the guest sees nothing: **the defect is mine**, at or after the
  model;
- **characters appear** → the release is accepted.

**R-KB1 still stands:** this release wires the path and cannot prove the wire
from the host. What changed today is that the board can now say which side of
the wire the silence is on.
