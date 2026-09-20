# R0474 — Gate 1 specification: count the overrun, and drain at a rate that matches the traffic

**2026-09-20.** Written against the tree at commit `63085615` — `uart0.c`,
`kbd_input.c`, `main.c`, `guest.c` and `check_input_integration.sh` read, not
recalled. Gate 0's record: `docs/research_gate0.md`; its source extract:
`docs/sources/bcm2711_ch11_pl011_uart.txt`.

**No ADR.** Nothing here changes a contract, a guest-observable behaviour or a
public signature — see §3, which is the reason the release stayed small.

---

## 1. The counter, where the bits already are

`uart0_getc_nb` reads `DR` and masks the error bits away. It stops doing that.

```c
static uint32_t g_uart0_rx_overruns;

int uart0_getc_nb(void)
{
    uint32_t dr;

    if ((MMIO32(UART0_FR) & UART0_FR_RXFE) != 0u) {
        return -1;
    }
    dr = MMIO32(UART0_DR);
    if ((dr & UART0_DR_OE) != 0u) {
        g_uart0_rx_overruns++;
    }
    return (int)(dr & 0xFFu);
}

uint32_t uart0_rx_overruns(void);   /* uart0.h */
```

with, beside the existing `UART0_FR_*` definitions:

```c
/* DR bits 11:8 are the per-character error flags. BCM2711 ARM Peripherals,
 * Table 173: "11 OE Overrun error. This bit is set to 1 if data is received
 * and the receive FIFO is already full." docs/sources/. */
#define UART0_DR_OE (1u << 11)
```

**Why the counter lives in `uart0.c` and not in the bridge.** The lost byte
never reaches the bridge — that is what being lost means. `bad_frame` is its
shadow, and a shadow cannot tell an overrun from a bad cable. The event is a
**UART** event and is counted where the UART is read.

**Why `DR` and not `RSRECR`.** Table 174 carries the same OE at bit 3, and
`IMSC`/`UARTOEINTR` would raise an interrupt. Both are extra work for the same
fact: the in-band bits arrive **in the value already loaded**, at no cost.

**One honest limit, stated because the datasheet states it.** OE means *a byte
arrived while the FIFO was full* — so the counter counts **overrun events, not
bytes lost**; a burst that overflows repeatedly may lose more than it counts.
The counter is therefore a floor, and the specification says so rather than
implying a byte-exact figure. **Registered as R-DR2.**

---

## 2. The cadence: the periodic hook already exists

`kbd_input_poll()` has one call site — `ks_field` — so UART0 is drained
**50.08 times a second**, which was ample for a keyboard and is not for a
mouse.

**And the guest loop already offers a far finer periodic callback**
(`guest.c:408`, `:530`):

```c
if (drain != NULL && (steps % DRAIN_EVERY) == 0u) {
    drain(drain_ctx);
}
```

`DRAIN_EVERY` is **32** (`guest.c:345`), and `main.c:2483` binds that callback
to `audio_drain_cb`. R0471's Gate 0 measured this site at **~28,300 calls per
second** on a committed board capture — about **566 per field**, against one
today.

**So the change is a local composition in `main.c`, and no seam moves:**

```c
static void ks_drain(void *ctx)
{
    audio_drain_cb(ctx);    /* unchanged, FIRST, in full */
    kbd_input_poll();       /* R0474: drain UART0 at the audio's cadence */
}
```

with `main.c:2483` passing `ks_drain` in place of `audio_drain_cb`.

**Order is normative**, for `ks_field`'s reason: the audio producer refills a
DMA chain against a deadline, and input work must not sit inside that.

**This is the same shape `ks_field` already is** — a composition `main.c` owns,
of two callbacks it already passes. `guest.h` is not touched, no signature
changes, and §6.3 is therefore not engaged. *(R0470's Gate 0 rejected a new
`guest_run_kickstart` parameter on exactly those grounds; this needs none.)*

---

## 3. What this deliberately does NOT do

- **No firmware change.** The 8 ms report floor is ratified (ADR-0034
  A1.2(16)) and exists so the Pi's recovery has samples when nothing moves.
- **No change to the bridge, the models, or the packet contract.**
- **No new public seam.** See §2.
- **No attempt to recover the lost byte.** The contract already handles loss:
  a SEQ gap clears both families and resynchronises. This release removes the
  cause and makes the effect visible; it does not add retransmission, which
  the link has no channel for.

---

## 4. The print

Beside the keyboard counters on the Kickstart status line (`main.c:1506-1510`,
read through `kbd_input_bridge()`), one field:

```
 uart_rx_overruns=<n>
```

**That line is the instrument Francesco reads at the bench**, and it is where
`kbd_bad_sync` already sits — so an overrun and its downstream shadow appear
side by side, which is what makes the diagnosis one glance instead of an
inference.

---

## 5. Acceptance criteria

**`uart0.c`, `kbd_input.c` and `main.c` compile in the cross target only**, so
the instrument discipline is R0470's: a structural guard for what no host test
can reach, and the board for the rest.

| # | criterion | instrument |
|---|---|---|
| **E1** | `uart0_getc_nb` reads `DR` **once**, tests `UART0_DR_OE`, and returns the low 8 bits; the mask no longer hides the flag | structural guard, comment-blind |
| **E2** | `UART0_DR_OE` is defined as `1u << 11` **with the datasheet quoted beside it** — not a bare constant (§7.2) | same guard |
| **E3** | `ks_drain` calls `audio_drain_cb` **first and complete**, then `kbd_input_poll` | same guard |
| **E4** | exactly **one** call site passes `ks_drain`, and `ks_field` still calls `kbd_input_poll` (the field-boundary drain is kept: it is what runs when the guest is not stepping) | same guard |
| **E5** | the status line prints `uart_rx_overruns=` read through `uart0_rx_overruns()` | same guard |
| **E6** | every clause of the guard is **shown to bite** on a mutation, each mutation verified to have changed the file first | a mutation run in the Gate 3 evidence |
| **E7** | `check_input_integration.sh` and `check_pointing_integration.sh` **still pass unchanged** — this release relaxes no guard | both guards |
| **E8** | host `verify` green, count reconciled | `cmake --build build --target verify` |
| **E9** | **the cross image builds and the cross `verify` passes** | `cmake --build build-rpi4-kickstart` and its `verify` target — **run at Gate 3, not assumed**, which is the criterion R0471 recorded and never executed |
| **E10** | **RTF-3 ≥ 1.15×** on the shipping image, and `ratio=100` held | Gate 4, on the board |
| **E11** | with the mouse moved hard, `uart_rx_overruns` is **0** — and if it is not, it says by how much | Gate 4, **Francesco's** |

**E9 is in this table because its absence is what cost the last sitting.**

**E10 is the one that could refuse the release.** A drain at 28,300 calls/s is
~566× more MMIO reads than today. R0467 exists because a per-CCK drive tick
cost the audio its margin, so this is measured and not assumed. **If RTF-3
falls below 1.15×, the cadence becomes a divisor** — poll every Nth drain call
— and the divisor is chosen from the measurement, not guessed.

---

## 6. Residuals

| id | statement | class | owner / trigger |
|---|---|---|---|
| **R-DR1** | the drain now runs at the audio producer's cadence, so a future change to `DRAIN_EVERY` silently changes the input rate too | coupling, disclosed | Platform Input; trigger: any release touching `DRAIN_EVERY` |
| **R-DR2** | `uart_rx_overruns` counts **overrun events, not bytes lost**: a burst that overflows repeatedly may lose more than it counts | disclosed limit | Platform Input; trigger: a capture where `bad_frame` far exceeds the overrun count |
| **R-DR3** | `uart0.c` and `main.c` have **no host test**; the guard and the board are the only instruments | disclosed limit | Platform Input; trigger: a bench defect a host test could have caught |

---

## 7. What Gate 3 will need

The three edits, the guard with its mutation run, host `verify` **and the cross
build with its own `verify`**, and then it stops — E10 and E11 are Francesco's.
