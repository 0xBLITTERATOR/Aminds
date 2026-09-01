# Interface Contract — RP2040 → Pi keyboard event packet (Solution B, v1)

*Companion to ADR-0034 D4. DRAFT / pre-Gate-0 for the codes it references,
but the **framing is our own invention**, not Amiga ground truth — so it can be
frozen now and is not itself a [G0] item. Frozen for real at R-d; R-c consumes
it.*

This is the one new architectural surface Solution B introduces: the boundary
between the two codebases (RP2040 firmware, Pi HAL). Freezing it lets the two
evolve independently. It carries **what a key did** — never keyboard-internal
decisions and never Amiga keyboard special codes (those are model-generated;
ADR-0034 D2).

---

## 1. Link layer

- **Baseline: UART, unidirectional RP2040 TX → Pi RX, 115200 8N1.**
  Rationale: even fast human typing is a few tens of events/second; at 5 bytes
  per event that is well under 1% of a 115200 line, so there is enormous
  headroom and no flow-control is needed. A reverse channel (e.g. a future
  keyboard-LED write) is **reserved, out of scope for v1**.
- **SPI is an admitted alternative**, deferred to R-d and chosen by measurement
  (§13 discipline) — it changes only the link layer, not the packet below.
- The link is a short, reliable on-board trace. The error handling in §4 is
  belt-and-suspenders, not a design load.

---

## 2. Packet — fixed 5 bytes, no inter-byte gaps assumed

| Byte | Name       | Value |
|------|------------|-------|
| 0 | `FRAME_VER` | `0xA1` — high nibble `0xA` = frame marker, low nibble `0x1` = protocol version. A fixed non-zero marker makes a silent/floating line (`0x00`/`0xFF` runs) detectably invalid and gives a resync anchor. |
| 1 | `SEQ`       | `0x00..0xFF`, increments per packet, wraps. Gap detection only. |
| 2 | `TYPE`      | `0x01`=MAKE, `0x02`=BREAK, `0x03`=RESET, `0x04`=STATUS. (`0x00` is never a valid type, so an all-zero frame is rejected.) |
| 3 | `ARG`       | MAKE/BREAK → **Amiga raw key code** `0x00..0x7F` (keymap already applied on the RP2040, ADR-0034 D5) — never a HID usage. RESET → `0x00`. STATUS → `0x01` attached, `0x00` detached. |
| 4 | `CHK`       | `FRAME_VER ^ SEQ ^ TYPE ^ ARG`. |

---

## 3. Semantics (how the Pi maps each packet to an Ordered Input Event)

- **MAKE(code)** → `am_kbd_post_event({AM_KBD_EV_MAKE, code})`.
- **BREAK(code)** → `am_kbd_post_event({AM_KBD_EV_BREAK, code})`.
- **RESET** → `am_kbd_post_reset()` (the `/KBRST` request; ADR-0034 D3.6).
- **STATUS detached** → release-all (synthesize BREAKs for every key the Pi
  believes is held) and mark the keyboard absent; **attached** → mark present,
  fresh state. Detach recovery is what keeps the Amiga from latching a phantom
  key when the USB keyboard is unplugged.

The RP2040 sends **STATUS attached** as its first packet on link bring-up. Caps
Lock is transmitted as ordinary MAKE/BREAK of code `0x62` (the RP2040 owns the
lock; ADR-0034 D3.5).

---

## 4. Integrity and recovery (reliable link ⇒ rare, but specified)

- **Bad `CHK` or bad `FRAME_VER`** → drop one byte, hunt forward for the next
  `0xA1`, resync on the next good checksum. Count it (§6.1 counters).
- **Unknown version** (low nibble ≠ `0x1`) → ignore the packet, log; do not
  guess a layout.
- **`SEQ` gap** → a packet was lost. Because a lost BREAK would strand a key
  down, the Pi issues **release-all** on any gap and logs it — a documented,
  conservative recovery (a missed MAKE simply never registers; a missed BREAK
  can no longer strand a key).

---

## 5. What this contract deliberately does NOT carry

- **Amiga keyboard special codes** `$FD/$FE/$F9/$FA/$78` — generated inside the
  CIA-A model (ADR-0034 D2), never transported.
- **Caps Lock lock state / LED** as a concept — it rides as plain MAKE/BREAK.
- **Timing** — no timestamps; the Deterministic Event Boundary and the CIA-A
  model own all timing. The packet says *what*, never *when*.

---

## 6. Reference codec (our contract, host-testable, [G0]-free)

Because the framing is ours, it can be pinned and round-trip tested outright
(unlike the Amiga wire encoding). Suggested shared header for R-c/R-d:

```c
enum { AM_PKT_MAKE=0x01, AM_PKT_BREAK=0x02, AM_PKT_RESET=0x03, AM_PKT_STATUS=0x04 };
#define AM_PKT_FRAME_VER 0xA1u
#define AM_PKT_LEN 5

// RP2040 side: fill a 5-byte frame. seq is the caller's running counter.
static inline void am_pkt_encode(uint8_t out[AM_PKT_LEN],
                                 uint8_t seq, uint8_t type, uint8_t arg) {
    out[0]=AM_PKT_FRAME_VER; out[1]=seq; out[2]=type; out[3]=arg;
    out[4]=(uint8_t)(out[0]^out[1]^out[2]^out[3]);
}
// Pi side: validate a candidate 5-byte frame. Returns true if well-formed.
static inline bool am_pkt_valid(const uint8_t f[AM_PKT_LEN]) {
    return f[0]==AM_PKT_FRAME_VER &&
           (uint8_t)(f[0]^f[1]^f[2]^f[3])==f[4] &&
           f[2]>=AM_PKT_MAKE && f[2]<=AM_PKT_STATUS;
}
```

R-c and R-d must share exactly this header and a round-trip host test
(`encode` then byte-wise resync+`valid`+decode), the same pass/fail discipline
as the other oracles.

---

## Feeding the Aminds Claude agent with this contract

Land this file where **both** releases that use it will auto-see it: as an
ADR-0034 companion under `docs/adr/` (or copied into each of R-c's and R-d's
`specs/`). Then in the R-c and R-d briefs, the agent's instruction is "implement
the decoder/encoder **against this frozen contract**, share the header verbatim,
and prove it with the round-trip host test" — never "design a link protocol".
The contract is an **input** the agent consumes, not a decision it makes; that
is what keeps the two codebases interoperable across independent releases.
