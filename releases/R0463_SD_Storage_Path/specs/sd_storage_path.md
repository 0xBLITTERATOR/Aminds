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

**Amended at Gate 3 (2026-09-15).** Changed before the code, in authority
order (§11.1):
- **A defect.** §4.1 omitted A2 §3.7.1.2 steps (7)–(9), the check of the
  response data. As a result, an R1 or R1b card status reporting an error was
  accepted as success. §4.1 step 6 now adds the check, §4.2 and §8.1 item 3
  refer to it, and I-SD5 records how it is read. §4.1's old steps 6–7 are
  now 7–8.
- **Gate 3 part 1's choices, now stated here.** The driver made choices that
  this file did not. They are now I-SD2 to I-SD8, plus CONV-SD6's longer
  timeout list (§1.1, §2, §3.7, §4.1, §4.2, §9).
- **Two A2 steps written in.** §3.6's write order and §4.1 step 1's DAT-line
  wait for data commands are both A2 text.
- **Owed rows.** Two "owed" rows in §9 are marked discharged.

**Amended again at Gate 3 (2026-09-15), after the main session's review:**
- **The DAT-line reset follows the error bits** (A2 §3.10.1), not only the
  command type: §4.1 step 7, I-SD6, and the new I-SD9.
- **CMD13 after every read and write call** (§4.3). It closes the gap
  I-SD5 left open, the last block's execution error, and I-SD5 is narrowed.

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
- `read` and `write` loop over single blocks (§4.2), then send one CMD13
  (§4.3).
- Every return code is one of a closed, named set, printed by the stage
  (§6).
- **No print inside this unit.** It runs inside a wait hook's caller chain,
  as the audio path does (ADR-0059 D3).

**Additions at Gate 3 (I-SD8).** `am_sd_rpi4.h` also declares:
- **The port.** `am_sd_rpi4_port_t` (32-bit read and write, the generic timer
  in µs, the barrier) and `am_sd_rpi4_init_port`. The logic reaches the
  controller only through the port, so the host test drives the shipped unit
  (§8.1).
- **The mailbox clock is an input.** The stage reads the §3.3 mailbox clock
  and sets `mbox_base_clock_hz` before init. The unit makes no mailbox call.
- **The §3.1 dump.** `am_sd_rpi4_read_as_found` (and `_port`) reads
  `000h`–`0FFh` as 64 words, read only, and `AM_SD_AS_FOUND_1V8` extracts
  *1.8V Signaling Enable*. The stage prints both.
- **`last_error`**, §6's raw values: the code, the step, the command index,
  *Present State*, the `030h` word (Normal and Error Interrupt Status), the
  Response, and whether the error path's own line reset timed out.
- **Helpers.** `am_sd_rpi4_divider` (§3.3, host-tested alone) and
  `am_sd_rpi4_error_name` (§6's spellings).
- **Argument checks.**
  - `read` and `write` before a successful init return `not-ready`.
  - A NULL buffer, or an LBA range past 2³² − 1, returns `argument`.
  - A count of 0 does nothing.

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
   - **Interpretation I-SD4.** A poll is one status read. The hook runs
     after every read that finds the bit not ready, and on every iteration
     of a timed wait.
   - A read that is ready at once calls no hook.
3. **Every register write is 32-bit** (CONV-SD1). BLOCK_SIZE, BLOCK_COUNT
   and TRANSFER_MODE are shadowed and written together, as COMMAND is
   written (CONV-SD1).
4. **Clock limits.**
   - While the SD clock is at or below 400 kHz, each register write is
     followed by a four-clock-period pause (CONV-SD1).
   - No SD clock below 200 kHz (CONV-SD1).
   - **Interpretation I-SD7.** When no SD clock is supplied, the pause
     uses the 200 kHz period, 20 µs.
     - This covers the time before the first *SD Clock Enable*, and the
       time while the clock is stopped for a change (§3.7 step 6).
     - Its period is then unknown, and 200 kHz is the longest period
       CONV-SD1 allows.
5. **Memory barriers.** Each service call is bracketed with `dsb sy`
   (ADR-0059 D2).
6. **Bounded waits.** Every wait loop has a timeout taken from the specs
   (§3), measured on the generic timer. A timeout is a named error, never a
   hang.
   - When the timeout has run out, the status is read once more before the
     timeout is reported (I-SD4).
   - Time spent in the hook therefore cannot turn a ready bit into a
     timeout.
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
- **Write order.** It is written before the Status Enables (§2 item 1),
  which are still 0 from §3.2's reset.
  - A2 §2.2.16 (PDF p. 86): when setting this register, *"prevent
    inadvertent timeout events by clearing the Data Timeout Error Status
    Enable"*.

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
     - "No response" is *Command Timeout Error* without *Command CRC Error*:
       A2 Table 2-26 (PDF p. 98), *"Response Timeout Error"*.
     - Any other command error on CMD8 is a bad response, and takes the
       retry.
3. **ACMD41** = CMD55 (RCA 0, R1), then CMD41.
   - Argument: HCS = 1, S18R = 0, XPC = 0, and the OCR voltage window set to
     the 3.2–3.4 V bits (the bit positions come from PL §5.1, transcribed at
     Gate 3). Response R3.
   - Repeat at intervals **shorter than 50 ms** (A2 §3.6 step (23); PL §4.4)
     until *Busy* = 1, for **at most 1 s** from the first ACMD41 (PL
     §4.2.3, PDF p. 69). If that runs out, refuse.
   - **Interpretation I-SD3.** The interval runs from one ACMD41 to the
     next. It is timed just before each CMD41 is written, after its CMD55
     completes.
     - An interval of 50 ms or more is refused as `acmd41-interval`. It is
       not silently continued, because a stalled wait hook can cause one
       (§8.1).
   - Then read CCS. If CCS = 0, refuse (CONV-SD4).
   - The SDIO steps (CMD5) are not taken. The card slot holds a memory card,
     and a card that does not answer ACMD41 is refused.
4. **CMD2** (R2), then **CMD3** (R6). If RCA = 0, repeat CMD3 (A2 §3.6 step
   (33)).
   - **Interpretation I-SD2.** CMD3 is repeated **at most once**, and a
     second RCA 0 is refused as `rca-zero`.
   - Step (33) (PDF p. 176) says *"the Host should issue CMD3 again"* and
     gives no bound.
5. **CMD7** with the RCA (R1b): the card moves to transfer state (PL §4.7.4,
   PDF p. 128).
6. **Data clock:**
   - run the clock change sequence (A2 §3.2.3) to the largest frequency
     ≤ 25 MHz;
   - then provide the PL §4.4 eight clocks before stopping (the clock is
     never stopped mid-transaction; A2 §3.2.2 forbids clearing *SD Clock
     Enable* while *Command Inhibit* is set).
   - Both *Command Inhibit* bits are polled to 0 first.
     - Timeout: **500 ms** (CONV-SD6).
     - On timeout the driver refuses with `dat-inhibit-timeout`.

**The identification's total time counts in the load stop** (ADR-0059 D3,
§8).

---

## 4. Transactions (A2 §3.7, PDF pp. 180–185)

### 4.1 A command without data

A2 §3.7.1.1–3.7.1.2:

1. Poll *Command Inhibit (CMD)* to 0, with a timeout of **100 ms**
   (CONV-SD6).
   - If the command uses the DAT lines, also poll *Command Inhibit (DAT)*,
     with a timeout of **500 ms** (CONV-SD6). That means an R1b command or a
     data command (§4.2).
   - A2 §3.7.1.1 step (2) (PDF p. 181): *"using DAT lines including busy
     signal"*.
2. Write Argument, then Command (index and response type per PL §4.7.4).
3. Poll *Command Complete*, with a timeout of **100 ms** (CONV-SD6).
4. Clear the status bit by writing 1, then read the Response.
5. **R1b:** additionally poll *Transfer Complete*, with a timeout of
   **500 ms**, taken from A2's Timeout Control note on 500 ms busy.
   - A Data Timeout Error that arrives with it is handled per I-SD6.
6. **Response check, for R1 and R1b** (CMD55, CMD7, CMD17, CMD24, and
   §4.3's CMD13). This is
   A2 §3.7.1.2 steps (7)–(9) (Figure 3-12, PDF pp. 182–183): *"Check for
   errors in Response Data"*, or else return *"Response Contents Error"*.
   - **What is checked.** The Response is the card status (PL §4.10.1, PDF
     p. 146). Its Error-type (E) bits in Table 4-42 (PDF pp. 147–148) are 31–26,
     24–19, 16, 15 and 3, mask `0xFDF98008`.
   - **If any E bit is set,** the command fails as `card-status`:
     - **Software Reset For CMD Line**, and for CMD17 and CMD24 also **For
       DAT Line**, as in step 7 (no error bit is set, so the data-command
       clause decides the DAT line);
     - the raw Response is recorded;
     - no retry.
   - The S-type bits are not checked (for example CURRENT_STATE,
     READY_FOR_DATA, APP_CMD), and neither are the reserved bits.
   - **Why the check is made at the call sites** rather than on every
     48-bit response: A2 Table 2-11 (PDF p. 60) gives *"R1, R5, R6, R7"* one
     response type, but their contents differ.
     - R6 carries only *"card status bits: 23,22,19,12:0"* in [15:0] (PL
       §4.9.5, PDF p. 144).
     - R7 carries an echo (PL §4.9.6, PDF p. 145).
   - **Interpretation I-SD5.** PL §4.10.1 says *"the status entries are
     always related to the previous issued command"*.
     - Type X is *"Detected and set during command execution"*.
     - Clear condition B clears *"with a delay of one command"*.
     - An E bit is acted on at the command whose Response carries it,
       whichever command it relates to.
     - An error detected while a block executes is carried by the next
       block's R1, or, after the last block, by §4.3's CMD13.
7. **Error Interrupt Status non-zero:** report the named error, then reset
   the lines according to the saved Error Interrupt Status (A2 §3.10.1,
   PDF p. 199):
   - **Software Reset For DAT Line** when a DAT-line error bit (D06–D04) is
     set. Step (5): *"If one of these bits (D06-04) is set to 1, go to step
     (6)"*.
     - It also runs for a data command (CMD17, CMD24), whatever the bits.
     - That includes step 6's refusal of a data command, where no bit is
       set.
   - **Software Reset For CMD Line** on every entry to this step.
     - A2's step (2) requires it when a CMD-line error bit (D03–D00) is set.
     - This driver runs it for every error (I-SD9).
   - **The other bits** (A2 §2.2.19, Table 2-25, PDF pp. 95–96):
     - D07 *Current Limit Error*;
     - D08 *Auto CMD Error*, D09 *ADMA Error*, D10 *Tuning Error*, D11
       *Response Error*;
     - D15–D12 *Vendor Specific Error Status*.

     §3.10.1 names no reset for them, so both lines are reset (I-SD9).
     D08–D15 are not expected: §2 item 1 enables D07–D00 only, and A2
     §2.2.21 (PDF p. 101) reads *"Setting to 1 enables Interrupt Status"*.
   - **Then clear the Error Interrupt Status bits by writing them as 1.** A2
     §3.10.1 steps (8)–(9) (PDF p. 199): *"Save previous error status"*,
     then *"Clear previous error status with setting them to 1"*.
   - **Return the error.** A line reset that does not return to 0 within
     **150 ms** (CONV-SD6) is recorded in `last_error`, and the original
     error is still the one returned (I-SD6).
8. **No retry inside the driver.** A failed load or write-back is reported
   and refused; the machine is not left mid-state (ADR-0059 D5).

**Interpretation I-SD6, the data-timeout status.**
- **Priority.** *Transfer Complete* with *Data Timeout Error* is a
  completion. A2 §2.2.18 (PDF p. 93): *"Transfer Complete has higher
  priority than Data Timeout Error"*.
  - The Data Timeout Error bit is cleared in the same write as Transfer
    Complete.
- **Data Timeout Error without Transfer Complete** is step 7's error:
  - `data-error` with both line resets, for CMD17 and CMD24;
  - `cmd-error` with both line resets, in CMD7's busy wait. Data Timeout
    Error is a DAT-line bit (step 7).
- **Any other Error Interrupt Status bit** is an error, even when the awaited
  bit is set.

### 4.2 One block read or write, not using DMA

A2 §3.7.2.1, Figure 3-13:

- Block Size = 512, Block Count = 1 [(1)(2)]. The argument is the LBA
  [(3)].
- Transfer Mode: single block, no DMA, direction [(4)]. Command: CMD17 (R1)
  or CMD24 (R1) [(5)].
- Command Complete as in §4.1 [(6)–(8)].
- **§4.1 step 6's response check** runs at [(8)], *"get necessary
  information of the issued command"* (PDF p. 185).
  - Figure 3-13 has no check step of its own.
  - A card-status error resets both lines, and no data is transferred.
- **The buffer wait.** *Buffer Read Ready* or *Buffer Write Ready* is polled
  with a timeout of **500 ms** (CONV-SD6).
  - It is part of the transfer.
  - An Error Interrupt Status bit during the wait is `data-error`, with both
    line resets.
- **Read:**
  - poll *Buffer Read Ready* [(14)] and clear it [(15)];
  - read 512 bytes from the Buffer Data Port [(16)], in 32-bit reads
    (CONV-SD1).
- **Write:**
  - poll *Buffer Write Ready* [(10)] and clear it [(11)];
  - write 512 bytes [(12)].
- Poll *Transfer Complete* [(19)] and clear it [(20)]. Timeout: **500 ms**
  (CONV-SD6). Data Timeout Error per I-SD6.
- Call the wait hook.

**Multi-block commands** (CMD18, CMD25, CMD12) are not used. This is
**CONV-SD5**, with the same trigger.

### 4.3 The status check after a call

CMD13 is sent after the last block of every `read` and `write` call, and
before the call returns. A call that transfers no block, or that has already
failed, sends none.

- **The command.** CMD13 SEND_STATUS, response R1 (PL §4.7.4 Table 4-23, PDF
  p. 129).
  - Argument: [31:16] RCA, [15] = 0, [14:0] stuff bits.
  - PL §4.10.1 (PDF p. 146): the card status is the R1 *"response to CMD13
    with argument b[15]='0'"*.
- **Card state.** The card accepts CMD13 in the states a block leaves it in.
  PL Table 4-35 (PDF p. 140) keeps *tran*, *data*, *rcv* and *prg* on CMD13.
- **Handling.** It is a command without data, sent through §4.1, including
  step 6's check. A set E bit refuses the call as `card-status`, at step
  CMD13:
  - Software Reset For CMD Line (step 7). CMD13 does not use the DAT lines.
  - The raw Response is recorded.
  - No retry.
- **Why it is needed.** Type X bits are *"Detected and set during command
  execution. The host can get the status by issuing a command with R1
  response"* (PL §4.10.1, PDF p. 146).
  - Within a call, a block's execution error surfaces in the next block's R1
    (§4.1 step 6).
  - After the last block nothing follows, so without CMD13 that error would
    not be seen.
- **Read as well as write.** Type X bits are not tied to writes.
  - CARD_ECC_FAILED (bit 21, E R X, Table 4-42, PDF p. 147) is *"Card
    internal ECC was applied but failed to correct the data"*.
  - Without CMD13, a bad last block of a read would reach FatFs as good data,
    and the load would not refuse it (ADR-0059 D5).
- **Cost.** One 48-bit command and response per call, not per block.
  - §8.3's stop bounds are totals, with no per-call term.
  - D7.6 measures them with this command included.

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
   - **The response check (§4.1 step 6).** A card-status E bit in the
     Response of CMD55, CMD7, CMD17 or CMD24 produces `card-status`:
     - the same resets;
     - the raw Response recorded;
     - no retry.
   - A status with only S-type bits set succeeds.
   - **The line resets follow the bits (§4.1 step 7):**
     - a Data Timeout Error in CMD7's busy wait resets both lines;
     - a CMD-line error on a command without data resets the CMD line only;
     - a bit outside D06–D00 resets both lines.
   - **CMD13 (§4.3):**
     - one CMD13, carrying the RCA, follows the last block of a clean read
       and of a clean write;
     - CARD_ECC_FAILED or ERROR in its Response refuses the call, named,
       with no retry;
     - CARD_ECC_FAILED in a later block's R1 refuses the call at that block,
       with no CMD13.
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
| CONV-SD6: timeouts A2 does not define (reset 150 ms, also the error path's line resets; command 100 ms, also *Command Inhibit (CMD)*; transfer 500 ms, also *Command Inhibit (DAT)*, R1b busy, the buffer wait (§4.2) and the inhibit wait before a clock stop (§3.7 step 6)) | convention | Platform Input | a timeout on a card that works elsewhere |
| CONV-SD7: data timeout 1110b | convention | Platform Input | a DAT timeout reported on a working card |
| CONV-SD8: quiet at two consecutive statuses before write-back | convention | Platform Input | a guest write lost between two quiet statuses |
| I-SD1: *SD Bus Power* is the controller's register, not the board rail | interpretation | Platform Input | boot 1: the card lost after Software Reset For All or found unpowered |
| I-SD2: CMD3 repeated at most once; a second RCA 0 refused (§3.7 step 4) | interpretation | Platform Input | `rca-zero` reported on a card that works elsewhere |
| I-SD3: an ACMD41 interval of 50 ms or more is refused as `acmd41-interval` (§3.7 step 3) | interpretation | Platform Input | `acmd41-interval` reported on the board |
| I-SD4: the hook runs after each not-ready status read; one re-read after a timeout (§2 items 2, 6) | interpretation | Platform Input | D7.6's hook-interval bound (≤ 144 µs) exceeded, with the longest gap in a run of polls that were ready at once |
| I-SD5 (narrowed): a card-status E bit is acted on at the command whose Response carries it. Within a call, a block's execution error is refused at the next block's R1, and after the last block at CMD13 (§4.1 step 6, §4.3). The unseen last-block error it first recorded is discharged by §4.3. | interpretation | Platform Input | `card-status` reported on the board with a bit that PL §4.10.1 relates to a different command from the one named |
| I-SD6: Transfer Complete with Data Timeout Error is a completion; Data Timeout Error alone resets both lines; a line reset timeout is recorded, not substituted (§4.1) | interpretation | Platform Input | a Data Timeout Error reported on the board, with or without Transfer Complete |
| I-SD9: the error path resets the CMD line for every error, not only D03–D00, and both lines for the bits A2 §3.10.1 does not name (D07–D15) (§4.1 step 7) | interpretation | Platform Input | a command failing on the board right after an error with only DAT-line bits set; any D07–D15 bit reported |
| I-SD7: with no SD clock supplied, CONV-SD1's pause uses the 200 kHz period (§2 item 4) | interpretation | Platform Input | boot 1: a register access lost or misread before the first SD Clock Enable or across the data clock change |
| I-SD8: interface additions beyond §1.1's four functions (the port, the mailbox clock as input, the dump, `last_error`, the divider, the names, the argument checks) | interface | Platform Input | the stage (Gate 3 part 2) needing a seam these do not give, or a print or mailbox call needed inside the unit |
| dosfstools and mtools on the development host | hand-off | Francesco | Gate 3 host tests |
| NIST SHA-256 example values fetched and pinned | discharged | R0463 Gate 3 part 1 (`4c00a854`) | pinned in `docs/sources/nist_sha256_example_values_identity.txt`, checked by `tests/host/test_sha256.c` |
| OCR 3.2–3.4 V bits, command response types and register bit fields transcribed with section numbers | discharged | R0463 Gate 3 part 1 (`4c00a854`) | transcribed in `src/hal/rpi4/am_sd_rpi4.h`, a section beside each constant; card-status E-bit mask added at this amendment |
