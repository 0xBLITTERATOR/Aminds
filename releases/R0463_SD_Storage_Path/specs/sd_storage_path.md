# R0463 — Specification: the SD storage path (Gate 1)

**Gate 1 (Manifest §31.3): specifications exist, requirements are clear,
validation criteria are defined.**

- **Design source.** This file specifies the behaviour, constraints,
  interfaces and validation that ratified ADR-0059 (revision 7) decides. It
  also decides the items that ADR-0059 assigns to Gate 1.
- **Authority.** Where this file and ADR-0059 disagree, ADR-0059 wins
  (§11.1). A disagreement is a defect in this file.
- **Licensed documents.** The two SD Association documents are cited by
  section and page and are not reproduced. They are local and git-ignored
  (`docs/references/`, `docs/sources/sda_specifications_receipt.txt`):
  - **A2**: *SD Host Controller Simplified Specification*, Part A2, 4.20;
  - **PL**: *Physical Layer Simplified Specification*, 9.10.
- **Page numbers** are PDF page numbers, followed by the printed page
  number.

---

## 1. Units and interfaces

All code lives in `src/hal/rpi4/` (ADR-0059 D9). No file under
`src/machine/` includes any of it.

### 1.1 `am_sd_rpi4` — the EMMC2 block device

**Addressing.**
- MMIO base `0xFE340000` (ADR-0059 D2), spelled once in the header, with its
  derivation.
- Register offsets and bit fields come from A2 §2.2, transcribed at Gate 3
  with the section number beside each one.

**Interface:**

```c
typedef struct am_sd_rpi4 am_sd_rpi4_t;         /* static, one instance */
int  am_sd_rpi4_init(am_sd_rpi4_t *sd);          /* §3; 0 = card ready  */
int  am_sd_rpi4_read(am_sd_rpi4_t *sd, uint32_t lba, uint8_t *buf, uint32_t count);
int  am_sd_rpi4_write(am_sd_rpi4_t *sd, uint32_t lba, const uint8_t *buf, uint32_t count);
void am_sd_rpi4_set_wait_hook(void (*hook)(void *), void *ctx);
```

**Behaviour:**
- `read` and `write` loop over single blocks (§4).
- Every return code is one of a closed, named set, printed by the stage
  (§6).
- **No print inside this unit.** It runs inside a wait hook's caller chain,
  as the audio path does (ADR-0059 D3).

### 1.2 `am_storage_rpi4` — the storage file

**No MMIO.** It is compiled hosted unchanged, with the block device injected
(ADR-0059 D8):

```c
typedef struct {
    int (*read)(void *dev, uint32_t lba, uint8_t *buf, uint32_t count);
    int (*write)(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count);
    void *dev;
} am_storage_blockdev_t;

int am_storage_list(const am_storage_blockdev_t *bd, /* prints via caller */ ...);
int am_storage_load(const am_storage_blockdev_t *bd, const char *name,
                    uint8_t *medium, uint32_t size);          /* §5.1 */
int am_storage_writeback(const am_storage_blockdev_t *bd,
                         const uint8_t *medium, uint32_t size); /* §5.2 */
```

**What it holds:**
- FatFs's `disk_*` seam (ADR-0060 S3);
- the guards (ADR-0059 D5);
- the SHA-256 (§7).

**Its static state** (ADR-0059 D9) has these sizes, decided here:

| item | size | why |
|---|---|---|
| data-sector list | 1,760 `uint32_t` | 901,120 / 512: the most sectors a DD image can occupy |
| load-time cluster sequence | 1,760 `uint32_t` | the most clusters, at a 512-byte cluster size |
| guard 1's walk buffer | 1,760 `uint32_t` | the same bound |

A card whose file needs more entries than these cannot exist for a
901,120-byte file. The bound is asserted.

---

## 2. Constraints

1. **Polled only.** Normal and Error Interrupt *Status Enable* are set, so
   the status bits latch (A2 §2.2.20–2.2.21, PDF p. 99). The *Signal Enable*
   registers (A2 §2.2.22–2.2.23) stay 0. No interrupt is taken.
2. **The wait hook is called on every poll** of any status bit, and after
   every block (N = 1, ADR-0059 D3).
3. **Every register write is 32-bit** (CONV-SD1). BLOCK_SIZE, BLOCK_COUNT
   and TRANSFER_MODE are shadowed and written together, as COMMAND is
   written (CONV-SD1).
4. **Clock limits.**
   - While the SD clock is at or below 400 kHz, each register write is
     followed by a four-clock-period pause (CONV-SD1).
   - No SD clock below 200 kHz (CONV-SD1).
5. **Memory barriers.** Each service call is bracketed with `dsb sy`
   (ADR-0059 D2).
6. **Bounded waits.** Every wait loop has a timeout taken from the specs
   (§3), measured on the generic timer. A timeout is a named error, never a
   hang.
7. **SDHC and SDXC cards only** (CCS = 1).
   - An SDSC card (CCS = 0) is refused with a printed message. This is
     **CONV-SD4**, a Gate 1 convention (§6.5).
   - Block addressing is then fixed at 512 bytes (PL §4.3.14, PDF p. 117).
   - CMD16 is never sent.
8. **1-bit bus, Default Speed.**
   - ACMD6 and CMD6 are never sent, and the data clock is ≤ 25 MHz (A2
     §2.2.15, PDF p. 81: *"the maximum SD Clock frequency is 25 MHz in
     normal speed mode"*).
   - This is **CONV-SD5**. Its trigger is D7.6's stop bound being exceeded.
9. **Signalling stays at 3.3 V** (ADR-0059 D2).
   - S18R = 0 in ACMD41, so the voltage switch procedure (A2 §3.6.1) never
     runs.
   - CMD11 is never sent.
   - *1.8V Signaling Enable* (A2 §2.2.25, Host Control 2, PDF p. 109) is
     read as found (ADR-0059 D7.2), and never written to 1.

---

## 3. Controller and card initialisation

This follows A2 §3.2–§3.6 and PL §4.2 and §6.4.1. The steps are ordered;
every number in brackets is an A2 sequence step.

### 3.1 Before the first write

This is boot 1's pre-touch block (ADR-0059 D7.1 and D7.3–D7.4). Print:
- the firmware revision;
- the mailbox clock `0x0000000c` rate and measured rate;
- the mailbox power device `0x00000000` state;
- **every A2 §2.1.1 register from `000h` to `0FFh`**, as found;
- *1.8V Signaling Enable*.

A2 §2.3.16 (*Host Controller Version*, `0FEh`) decides the clock divider
mode (§3.3).

### 3.2 Reset

- **Software Reset For All** (A2 §2.2.17, PDF p. 88): *"During its
  initialization, the Host Driver shall set this bit to 1"*. Write it, then
  poll it back to 0.
  - **Timeout: 150 ms.** A2 gives none, so this is the clock-stable timeout
    reused (CONV-SD6).
- **Interpretation I-SD1.** A2 says this reset clears the controller's RW
  bits, including *SD Bus Power*.
  - *SD Bus Power* is the controller's register (A2 §2.2.12, PDF p. 76). It
    is not the board's supply rails, which ADR-0059 CONV-SD3 leaves
    untouched.
  - Whether it gates the card's supply on this board is unknown (HYP-SD4's
    domain).
  - Boot 1 shows it: the as-found dump, then whether the card answers after
    §3.4.

### 3.3 Clock

A2 §3.2.1 and §3.2.3; PL §4.2 (identification at fOD) and §4.4.

**The base clock:**
- *Base Clock Frequency For SD Clock* (A2 §2.2.26), or, if that field reads
  0, the mailbox clock `0x0000000c`. A2 §3.2.1 step (1): *"the Host System
  shall provide this information to the Host Driver by another method"*.
- A base clock that is 0 in both is refused.

**The divider:**
- Host Controller Version ≥ 3.00 uses the 10-bit divided mode: divisor
  2N (A2 §2.2.15, PDF p. 82).
- Otherwise it uses the 8-bit power-of-two mode (PDF p. 81).
- In both cases, pick *"the smallest possible divisor which results in a
  clock frequency that is less than or equal to the target frequency"*
  (PDF p. 82).
- Programmable Clock Mode is not used, and *Preset Value Enable* stays 0.

**Identification clock:** target 400 kHz, and the result must be ≥ 200 kHz
(CONV-SD1). PL §4.2.1 initialises the card *"with 400KHz clock frequency"*,
and PL §4.4 allows 100–400 kHz during ACMD41. A result outside 200–400 kHz
is refused.

**Sequence:**
- set the divisor [A2 3.2.1 (2)];
- *Internal Clock Enable* [(3)];
- poll *Internal Clock Stable* for up to **150 ms** [(4)], the timeout A2
  §3.2.1 defines;
- *SD Clock Enable* [A2 3.2.2 (1)].

### 3.4 Bus power (A2 §3.3)

- Read the Capabilities voltage support [(1)]. If 3.3 V is not supported,
  refuse.
- Set *SD Bus Voltage Select for VDD1* = 111b (3.3 V) and *SD Bus Power for
  VDD1* = 1 [(2)(3)] (A2 §2.2.12, PDF p. 76).
- Steps (6)–(8), the voltage change, never run: only 3.3 V is used.

### 3.5 Card power-up wait

PL §6.4.1.1 (PDF p. 300): the card is ready *"within 1ms"* and *"may use up
to 74 clocks"*. The host waits **the longer of 1 ms and 74 SD clock
periods** with SD clock running. That is 1 ms at 200–400 kHz.

### 3.6 Data timeout (A2 §3.5)

- *Data Timeout Counter Value* = **1110b**, the largest defined value (A2
  §2.2.16, PDF p. 86).
- This is **CONV-SD7**. A2's Implementation Note allows timeouts longer than
  500 ms regardless of card capacity.

### 3.7 Card identification

A2 §3.6 (Figure 3-9, PDF pp. 173–176) for the memory path only; PL §4.2.2–4.2.3.
Each command goes through §4.1.

1. **CMD0** (no response).
2. **CMD8**, argument VHS = 0001b (2.7–3.6 V), check pattern `0xAA` (PL
   §4.3.13, PDF p. 116). Response R7.
   - The response must echo VHS and the check pattern, with a valid CRC. If
     it does not, retry steps 1–2 once (A2 §3.6 step (4)), then refuse.
   - **No response to CMD8** means a Version 1.x card. That card is SDSC, so
     it is refused (CONV-SD4).
3. **ACMD41** = CMD55 (RCA 0, R1), then CMD41.
   - Argument: HCS = 1, S18R = 0, XPC = 0, and the OCR voltage window set to
     the 3.2–3.4 V bits (the bit positions come from PL §5.1, transcribed at
     Gate 3). Response R3.
   - Repeat at intervals **shorter than 50 ms** (A2 §3.6 step (23); PL §4.4)
     until *Busy* = 1, for **at most 1 s** from the first ACMD41 (PL
     §4.2.3, PDF p. 69). If that runs out, refuse.
   - Then read CCS. If CCS = 0, refuse (CONV-SD4).
   - The SDIO steps (CMD5) are not taken. The card slot holds a memory card,
     and a card that does not answer ACMD41 is refused.
4. **CMD2** (R2), then **CMD3** (R6). If RCA = 0, repeat CMD3 (A2 §3.6 step
   (33)).
5. **CMD7** with the RCA (R1b): the card moves to transfer state (PL §4.7.4,
   PDF p. 128).
6. **Data clock:**
   - run the clock change sequence (A2 §3.2.3) to the largest frequency
     ≤ 25 MHz;
   - then provide the PL §4.4 eight clocks before stopping (the clock is
     never stopped mid-transaction; A2 §3.2.2 forbids clearing *SD Clock
     Enable* while *Command Inhibit* is set).

**The identification's total time counts in the load stop** (ADR-0059 D3,
§8).

---

## 4. Transactions (A2 §3.7, PDF pp. 180–185)

### 4.1 A command without data

A2 §3.7.1.1–3.7.1.2:

1. Poll *Command Inhibit (CMD)* to 0. For an R1b command, also poll
   *Command Inhibit (DAT)*.
2. Write Argument, then Command (index and response type per PL §4.7.4).
3. Poll *Command Complete*, with a timeout of **100 ms** (CONV-SD6).
4. Clear the status bit by writing 1, then read the Response.
5. **R1b:** additionally poll *Transfer Complete*, with a timeout of
   **500 ms**, taken from A2's Timeout Control note on 500 ms busy.
6. **Error Interrupt Status non-zero:** report the named error, run
   **Software Reset For CMD Line**, and, for data commands, **For DAT Line**
   (A2 §3.8.4, PDF p. 192). Then return the error.
7. **No retry inside the driver.** A failed load or write-back is reported
   and refused; the machine is not left mid-state (ADR-0059 D5).

### 4.2 One block read or write, not using DMA

A2 §3.7.2.1, Figure 3-13:

- Block Size = 512, Block Count = 1 [(1)(2)]. The argument is the LBA
  [(3)].
- Transfer Mode: single block, no DMA, direction [(4)]. Command: CMD17 (R1)
  or CMD24 (R1) [(5)].
- Command Complete as in §4.1 [(6)–(8)].
- **Read:**
  - poll *Buffer Read Ready* [(14)] and clear it [(15)];
  - read 512 bytes from the Buffer Data Port [(16)], in 32-bit reads
    (CONV-SD1).
- **Write:**
  - poll *Buffer Write Ready* [(10)] and clear it [(11)];
  - write 512 bytes [(12)].
- Poll *Transfer Complete* [(19)] and clear it [(20)]. Timeout: **500 ms**
  (CONV-SD6).
- Call the wait hook.

**Multi-block commands** (CMD18, CMD25, CMD12) are not used. This is
**CONV-SD5**, with the same trigger.

---

## 5. Storage behaviour

This part is ADR-0059 D4–D6; only the choices that ADR assigns to Gate 1 are
added.

### 5.1 Load, inside `ks_on_start` before `gov_prime()`

The directory is `/aminds/disks/` (D6). Load follows D5: one cluster at a
time, recording the list and the sequence, and refusing any repeat. On
success it:
- inserts the medium (R0462);
- prints the entry count, the byte count, the stop's duration, and the
  SHA-256 of the loaded bytes (§7).

### 5.2 Write-back

**The quiet interval.** A write-back runs at a status t ≥ 65 s only when:
- R0462's writes-quiet query reported quiet at **both** this status and the
  previous one (5 s apart);
- the change indicator is equal at both, and differs from the last
  write-back's mark.

This is **CONV-SD8**. Its trigger is a guest write lost between two quiet
statuses.

**The write-back sequence:** guards 1–5, the write, then the printed lines
of ADR-0059 D8's boot 2.

---

## 6. Output lines

**Every line starts with `[R0463]`.**

**Every named error has one line**, with its code, the step, and the raw
register values that decided it: *Present State*, *Normal* and *Error
Interrupt Status*, and the *Response*.

**Refusals always print.** A refusal is a line, never silence:
- SDSC card;
- no CMD8 response;
- ACMD41 timeout;
- 1.8 V signalling;
- no 3.3 V support;
- base clock 0;
- a FAT that is not FAT32;
- a missing directory;
- a guard failure.

The exact spellings are fixed at Gate 3 and checked by a repository script,
in the style of `tests/check_display_window_spelling.sh`.

---

## 7. SHA-256

- **Source: FIPS 180-4** §6.2, §5.1.1, §4.2.2 and §5.3.3
  (`docs/sources/fips_180_4_identity.txt`).
- **Written by Aminds.** It is not third-party code (ADR-0059 D9).
- **Host-tested** against NIST's published example values, which FIPS 180-4
  refers to its CSRC examples page for. Gate 3 fetches and pins them.
- **Streaming interface.** The medium is hashed in place, without a copy.

---

## 8. Validation criteria

### 8.1 Host (Gate 4), `verify`-registered

Everything in ADR-0059 D8's host lists, plus:

1. **The identification state machine** (§3.7), against a scripted fake
   controller that answers per A2 and PL:
   - SDHC is accepted;
   - SDSC with CCS = 0 is refused;
   - no CMD8 answer is refused;
   - an ACMD41 busy reply for 1.1 s is refused at 1 s;
   - a bad CMD8 echo is retried once, then refused;
   - RCA 0 makes CMD3 repeat.
2. **The divider:** each mode picks the smallest divisor giving a frequency
   ≤ target; identification in 200–400 kHz, or refusal, for a table of base
   clocks including 0.
3. **The error path:** an Error Interrupt Status bit produces a CMD-line
   reset (and a DAT-line reset for data commands), a named error, and no
   retry.
4. **The wait hook:** called at least once per poll iteration and once per
   block. Checked by counting calls in the fake.
5. **SHA-256:** NIST's example values, and one 901,120-byte vector computed
   independently on the host with `sha256sum`.
6. **CONV-SD8:** no write-back after a single quiet status; a write-back
   after two with a changed indicator; none after two with an unchanged one.

### 8.2 Host images

- **FAT images:** built with Debian's **dosfstools** (`mkfs.fat`) and
  **mtools** (`mcopy`, `mdir`), at the package versions recorded when
  installed. Neither is on the development host today (Register:
  hand-off).
- **Corruptions:** made by raw byte edit, never through FatFs.

### 8.3 Board (Gate 4, Francesco's, serialised after R0462 Gate 3)

Exactly ADR-0059 D7 and D8.

**Pre-declared bounds for D7.6:**
- the load stop, identification included, is **≤ 5 s**;
- a write-back stop is **≤ 5 s**;
- with the polled fallback live, the longest interval between hook calls is
  **≤ 144 µs**.

A bound that is exceeded fires CONV-SD5's trigger and C-SW1's trigger (a).

**Boot 2's working copy:**
- its `s/startup-sequence` is edited by Francesco in **FS-UAE**, which is
  independent of Aminds (ADR-0059 D8, C-1 option (a));
- the host records the working copy's SHA-256 before and after.

---

## 9. Register (moves to the milestone state file at Gate 5)

| item | class | owner | trigger |
|---|---|---|---|
| CONV-SD4: SDHC/SDXC only; SDSC refused | convention | Platform Input | a card refused as SDSC that Francesco wants to use |
| CONV-SD5: 1-bit bus, Default Speed, single-block commands | convention | Platform Input | D7.6 over its 5 s bound |
| CONV-SD6: timeouts A2 does not define (reset 150 ms, command 100 ms, transfer 500 ms) | convention | Platform Input | a timeout on a card that works elsewhere |
| CONV-SD7: data timeout 1110b | convention | Platform Input | a DAT timeout reported on a working card |
| CONV-SD8: quiet at two consecutive statuses before write-back | convention | Platform Input | a guest write lost between two quiet statuses |
| I-SD1: *SD Bus Power* is the controller's register, not the board rail | interpretation | Platform Input | boot 1: the card lost after Software Reset For All or found unpowered |
| dosfstools and mtools on the development host | hand-off | Francesco | Gate 3 host tests |
| NIST SHA-256 example values fetched and pinned | owed | R0463 Gate 3 | Gate 3 |
| OCR 3.2–3.4 V bits, command response types and register bit fields transcribed with section numbers | owed | R0463 Gate 3 | Gate 3 |
