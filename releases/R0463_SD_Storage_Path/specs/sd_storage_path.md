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

**Amended at Gate 3 part 2 (2026-09-16), before `am_storage_rpi4.c` was
written**, in authority order (§11.1):
- **§1.2's interface is written out** as it ships: the caller-supplied medium
  view and writes-quiet callback (**I-SD10**, because ADR-0061 is still a
  draft and no `src/machine/` header may be included), the caller-supplied
  print and clock, the stop's start timestamp, the status sampler that owns
  CONV-SD8, and the closed set of return codes. §1.2's old three-line sketch
  had no place for any of them.
- **§5.1 and §5.2 state what the code must do at the edges** the ADR leaves
  to Gate 1/3: a refused load leaves the medium's bytes zeroed, the
  write-back mark is taken at the end of a load and moved by **every**
  write-back attempt, successful or refused (**I-SD11**).
- **§6 fixes the storage unit's exact lines and code spellings.**
- **§8.1 gains item 7**, the storage unit's own host criteria, and **§8.2
  records the image tools actually installed**, with their Debian versions;
  its Register row is discharged.

**Amended at Gate 3 part 3 (2026-09-16), before the build change**, in
authority order (§11.1). This part builds the unit into the image and pins its
output; it wires no stage (ADR-0061's medium is R0462's Gate 3, not yet built):
- **§1.2 gains the line prefix, spelled once** (**I-SD12**). §6 said the
  `[R0463] ` prefix "is the stage's, spelled once there" and there is no stage
  code yet, so the spelling would have had no home until the wiring release;
  it is authored now, as `AM_STORAGE_LINE_PREFIX` in `am_storage_rpi4.h`, and
  the check pins it.
- **§1.1 states the wait hook's default**: unset until the stage installs it,
  and unset means a no-op, not a skipped poll (**I-SD14**).
- **§6 names the spelling check** (`tools/check_r0463_line_spelling.sh`) and
  what it pins: the prefix, §6's five line shapes, the 25 storage code
  spellings and the block device's 25 error names.
- **§8.1 gains items 8, 9 and 10**: the hook's default, the spelling check,
  and the **image-retention statement** (**I-SD13**) — nothing calls the
  storage unit yet, so the link may drop it; the image keeps it deliberately,
  and `tools/check_rpi4_boot_image.sh` asserts it is there. Without that,
  ADR-0059 D3's own boot-image clause guards a path the image does not carry.
- **Owed rows discharged** in §9: the wait-hook setter, the boot-image clause,
  and the confinement and `f_*` call checks.

**Amended at Gate 3 part 4 (2026-09-16), before the stage was written**, in
authority order (§11.1). This part wires the stage: the load inside
`ks_on_start` before `gov_prime()`, the write-back from the t = 65 s status,
the wait hook's install, and `am_sd_rpi4.c` entering the image.

- **I-SD10's provisional view is CHECKED against the ratified ADR-0061 and
  KEPT**, with the reason written into §1.2. Its Register trigger ("ADR-0061
  ratified with a different medium interface") did not fire: the ratified
  `am_disk_medium_t` is exactly what the adapter assumed.
- **§5.1 gains the stage's load sequence** and the image it loads
  (**I-SD16**): the mailbox read-backs and the as-found dump before the first
  write, then init, list, load, insert — and what a refusal at each step
  leaves behind.
- **§5.2 gains the stage's write-back wiring** (**I-SD17**): `am_storage_status`
  at *every* status with `window_open` = (t ≥ 65 s), so the t = 60 s status
  cannot carry a stop, and `gov_prime()` alone as the resume (ADR-0059 D3).
- **§6 gains the stage's own lines** (**I-SD18**), which §6 had left unspelled
  because only the unit existed: the pre-touch block, the driver's error line
  with its raw registers, and the prefix applied. The spelling check now pins
  them too.
- **§8.1 gains items 11–13**, and **I-SD13's retention is re-measured** now
  that a real caller exists.
- **Owed rows discharged** in §9: the stage wiring itself.

**Amended at Gate 4 (2026-09-16), the host half**, in authority order (§11.1).
Gate 4 discharges §8.1 item by item; three of them were not yet what they say:

- **§8.1 item 7 gains guard 5's `short-write` branch (I-SD20).** ADR-0059 D8's
  write path pre-declares *"guard 5 printing the error line on a short
  write"*, and the Gate 3 suite never reached it: its two guard-5 cases drive
  the **card** into failing (`write`, `sync`), which is a different branch.
  §8.1 item 7 now states the case and how it is reached.
- **§8.1 items 9 and 13 name the harness that shows their clauses bite.** Both
  criteria say "shown to bite"; Gate 3 did it by hand, once, and recorded the
  result in prose. It is now `tests/host/check_r0463_clauses_bite.sh`.
- **I-SD15 is decided** (§7, §9): accepted with the four warnings that
  pre-date the release, on the analyser note the Gate 3 disclosure did not
  have.

Nothing else in §8.1 changed: the other eleven items were verified against the
test sources check by check, and hold.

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

**The wait hook's default, Gate 3 part 3 (I-SD14).** `am_sd_rpi4_set_wait_hook`
is the unit's only hook seam (ADR-0059 D3 item 2), and it is **unset until the
stage installs the audio drain through it**.
- Unset means **the poll still happens and the hook call is skipped**, never a
  skipped poll: the cadence of §2 item 2 is a property of the driver's loops,
  not of the hook being installed.
- `NULL` uninstalls, returning the unit to that same default.
- The setter is **not called anywhere in this part**: this part wires no
  stage, so the shipped default is the no-op. The stage's install is the
  wiring release's, beside `main.c`'s other two hook installs (D3 item 2).
- Host criterion: §8.1 item 8.

### 1.2 `am_storage_rpi4` — the storage file

**No MMIO.** It is compiled hosted unchanged, with the block device injected
(ADR-0059 D8):

```c
typedef struct {
    int (*read)(void *dev, uint32_t lba, uint8_t *buf, uint32_t count);
    int (*write)(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count);
    void *dev;
} am_storage_blockdev_t;
```

**Everything else the unit needs is also caller-supplied. Interpretation
I-SD10**, Gate 3 part 2, because §1.2's three-line sketch above left no place
for the print, the clock, the medium or the quiet query:

```c
typedef struct {                              /* §6: the unit never formats
                                                 to a device, it hands a
                                                 finished line to the stage */
    void     (*print)(void *ctx, const char *line);
    uint64_t (*now_us)(void *ctx);            /* the stop's end             */
    void     *ctx;
} am_storage_env_t;

typedef struct {                              /* R0462's medium, viewed      */
    uint8_t  *bytes;                          /* AM_STORAGE_DD_BYTES of them */
    uint32_t *generation;                     /* the change indicator (D10)  */
    void    (*quiet)(void *ctx, am_storage_quiet_t *out);   /* writes-quiet  */
    void     *quiet_ctx;
} am_storage_medium_view_t;

int am_storage_list(const am_storage_blockdev_t *bd,
                    const am_storage_env_t *env);                   /* §5.1 */
int am_storage_load(const am_storage_blockdev_t *bd,
                    const am_storage_env_t *env, const char *name,
                    const am_storage_medium_view_t *medium,
                    uint64_t stop_start_us);                        /* §5.1 */
int am_storage_status(const am_storage_medium_view_t *medium,
                      int window_open);                             /* §5.2 */
int am_storage_writeback(const am_storage_blockdev_t *bd,
                         const am_storage_env_t *env,
                         const am_storage_medium_view_t *medium,
                         uint64_t stop_start_us);                   /* §5.2 */
const char *am_storage_error_name(int code);                        /* §6   */
```

**Why a view and not R0462's type (I-SD10).** ADR-0061 was a draft when this
interface was written. Including `am_disk_medium.h` would have made an
unratified interface an architectural dependency (§4.3.1) and would have put a
`src/machine/`-facing header inside the HAL storage file. The stage adapts
R0462's `am_disk_medium_t` — `uint8_t bytes[901120]`, `uint32_t generation`,
and its writes-quiet query — to this view in three assignments.

**Checked against the ratified ADR-0061 at Gate 3 part 4, and KEPT.** The
trigger above did not fire: the ratified `am_disk_medium_t` is exactly what
the adapter assumed — `bytes[AM_DISK_MEDIUM_BYTES]` with
`AM_DISK_MEDIUM_BYTES` = 901,120, and a `uint32_t generation` the machine
advances only when a decoded write changes a byte. The question §1.2 owed —
*can the view now simply BE the medium?* — is answered **no**, on the ratified
text itself:

- **Writes-quiet is not a medium field.** ADR-0061 D5.4 puts it on the
  machine, `am_machine_disk_writes_quiet`, forwarding to the drive; the
  medium carries bytes and a counter and nothing else. Two of the view's four
  members therefore have no medium to come from, whatever this file includes.
- **The one collapse actually available** — replacing `bytes` and
  `generation` with a single `am_disk_medium_t *` — would make this unit name
  a machine type and include a machine header to save two assignments in one
  caller, and would oblige every host case to build an 880 KiB machine object
  where an array does. Rejected under §6.5.
- The adapter is what §1.2 predicted: three assignments and a thunk that
  forwards to the machine's query. §8.1 item 11 now drives the unit through a
  view built over a **real** `am_disk_medium_t`, so the adapter is exercised
  rather than asserted.

**New trigger: ADR-0061 changing `am_disk_medium_t`'s field set, or moving
the writes-quiet query onto the medium.**

- `AM_STORAGE_DD_BYTES` is 901,120 (ADR-0059 Context item 5), spelled once.
  The `size` argument of the old sketch is gone: the size is not the caller's
  to choose.
- `stop_start_us` is the stop's start, taken by the stage before the card is
  touched, so that the printed duration includes the identification
  (§3.7) the stage performs before the load.
- **Every entry point returns one of §6's closed, named set**, and prints
  exactly one line before returning.
- **`AM_STORAGE_LINE_PREFIX` is `"[R0463] "`, spelled once, in
  `am_storage_rpi4.h` (I-SD12).** §6 makes the prefix the stage's; the stage
  does not exist yet, so authoring it there would have meant either a second
  spelling later or a line the check cannot pin. The unit still hands its
  lines **without** the prefix — the header publishes the spelling, it does
  not apply it — so §1.2's `print` contract is unchanged. The stage prepends
  this macro. **Trigger: a printed line that does not start with it.**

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
901,120-byte file. The bound is asserted: a load that would exceed it is
refused (`list-bound`) rather than truncated.

**It also holds**, for the write-back to have anything to compare against:
the load's path, the load's `fp->dir_sect`, the cluster-size in bytes, the
last two writes-quiet samples (CONV-SD8) and the last write-back's mark
(§5.2).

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
- inserts the medium (R0462) — the stage's act, not the unit's (D9: the unit
  owns no image bytes);
- prints the entry count, the byte count, the stop's duration, and the
  SHA-256 of the loaded bytes (§7).

**The listing is its own call** (`am_storage_list`), because D8's boot 1
lists the directory and then loads one named file. It mounts, opens
`/aminds/disks/`, prints one line per entry and then the entry count. A
`FILINFO`'s long name is copied out **bounded**, into a buffer of at least
`FF_LFN_BUF + 1` bytes, stopping at the NUL (ADR-0060 S3.7, CVE-2026-6688).

**The load, step by step** (`am_storage_load`):
1. **The name.** The path is `/aminds/disks/` + `name`, composed here; the
   directory is spelled once (D6). A name that is empty, longer than
   `FF_MAX_LFN`, or that contains `/` or `\` is refused (`argument`): the
   caller names a file in that directory, never a path.
2. **Mount** (`f_mount`, `opt = 1`). A mount failure is `mount`; a mounted
   volume whose `fs_type` is not `FS_FAT32` is refused as `not-fat32` (D4).
3. **Open** `FA_READ`. `FR_NO_PATH` is `no-directory` (D6), any other failure
   `open`.
4. **The size.** A size other than `AM_STORAGE_DD_BYTES` is refused
   (`size`). This is checked **before** any data is read.
5. **The read.** `f_read` of exactly one cluster's bytes per call, into the
   medium at the matching offset, until 901,120 bytes are read. A short read
   or an `f_read` failure is `read` — that is where a bad-cluster mark and a
   short chain land (D5, `ff.c` `FR_INT_ERR`).
6. **What is recorded**, exactly D5's three things: `fp->clust` after each
   `f_read` (the cluster sequence), every sector of every `disk_read` whose
   buffer lies inside the medium's bytes (the data-sector list), and
   `fp->dir_sect`.
   - A cluster already in the sequence refuses the load
     (`duplicate-cluster`); a sector already in the list refuses it
     (`duplicate-sector`). That is D5's cycle refusal, and it is what makes
     the bound of §1.2's table reachable only by a cycle.
   - **Which of the two fires, measured at Gate 3:** `duplicate-sector`. A
     revisited cluster's sectors are recorded at the seam, inside the `f_read`
     that re-reads them, before that `f_read` returns and the load records the
     cluster; and cluster-to-sector mapping is injective, so a repeated
     cluster always repeats its sectors first. The cluster check is the
     backstop behind it — it is what would catch a repeat whose data read did
     not land in the medium. Both are kept: D5 names both.
   - **A loop-back beyond the file's last cluster is not seen, and is not a
     defect.** The load reads exactly 901,120 bytes and stops, so it never
     follows the last cluster's link (D5: "The check is bounded by the file's
     size, because `f_read` stops there"). Guard 1's walk has the same bound.
7. **Close**, and hash the medium's bytes (§7).

**A refused load leaves the medium's bytes zeroed (I-SD11).** D8 requires
"the medium left empty" after a refusal, and the load writes into those bytes
as it reads: a partial image is not an empty medium. The `generation` is not
touched — it is R0462's.

**On success the write-back mark is set** to `*medium->generation` as read at
the end of the load (§5.2), and the two CONV-SD8 samples are cleared. The
stage's insert must therefore not move the generation after the load returns;
if R0462's insert does move it, the first eligible status writes the same
bytes back once, harmlessly. (I-SD11, with ADR-0061's ratification as its
trigger.) **Checked at Gate 3 part 4:** ratified ADR-0061 D1 advances
`generation` *"never at insert, eject or reset"*, so the mark taken at the end
of the load is still the medium's generation when the machine's first step
runs.

**The stage's own sequence, Gate 3 part 4 (I-SD16).** The load stop runs
inside `ks_on_start`, **before** `gov_prime()` (ADR-0059 D3), and is the whole
of the stage's card work:

1. **The stop's start is sampled first**, before any mailbox or card access,
   and is what `stop_start_us` carries, so the printed duration includes the
   mailbox read-backs, the dump and the identification (§3.7).
2. **The mailbox read-backs** (ADR-0059 D7.3, D7.4), read-only: the firmware
   revision, the EMMC2 clock `0x0000000c` rate and measured rate, and the
   power device `0x00000000` state. They are exported from `am_fb_rpi4.c`,
   because that file owns the mailbox's one message buffer (ADR-0059 D2), and
   are called in sequence after `am_fb_rpi4_init`, never concurrently with
   another message.
3. **The as-found dump** (§3.1) and *1.8V Signaling Enable*, read **before the
   first write to the controller** (D7.1, D7.2).
4. **`mbox_base_clock_hz` is handed in** from step 2 (§1.1: the unit makes no
   mailbox call), then `am_sd_rpi4_init`. A failed clock query hands in 0,
   which §3.3 refuses only if Capabilities' base clock is 0 as well.
5. **`am_storage_list`**, then **`am_storage_load`** of the image named below.
6. **`am_machine_disk_insert` on success only.**

**The image is `Wb13_1.adf`** (ADR-0059 D8 boot 1), spelled once in the stage.

**A refusal at any step leaves the machine with no diskette, and the stage
goes on.** This is decided here, not left to the code:

- Halting would make a card fault an unbootable image, and ADR-0059 D8's
  boot 1 expects the stage to print its refusal and continue.
- Inserting anyway is worse than not inserting: a refused load leaves the
  bytes zeroed (I-SD11), so the guest would be handed a blank diskette
  instead of an empty drive.
- The refusal is always printed (§6), so a boot that reaches Kickstart
  without a diskette says why.

Because the load precedes the prime, **no resume is needed** (ADR-0059 D3):
the governor and the ADR-0056 D8 counters start after it.

### 5.2 Write-back

**The quiet interval.** A write-back runs at a status t ≥ 65 s only when:
- R0462's writes-quiet query reported quiet at **both** this status and the
  previous one (5 s apart);
- the change indicator is equal at both, and differs from the last
  write-back's mark.

This is **CONV-SD8**. Its trigger is a guest write lost between two quiet
statuses.

**Who evaluates it.** `am_storage_status` is called at **every** status and
keeps the last two samples; `window_open` is the stage's statement that this
status is at t ≥ 65 s (D3). It returns 1 only when all of CONV-SD8 holds.
`am_storage_writeback` **re-checks the same condition** from those samples
and refuses (`not-due`) without touching the card if it does not hold: guards
3 and 4 are not the caller's to skip.

**The mark moves on every attempt (I-SD11).** After a write-back — completed
*or* refused by a guard — the mark becomes the generation that attempt
carried. A refused attempt is therefore not retried at the next status 5 s
later; the next guest change makes a new attempt, with the guards run again.
The alternative, retrying the same refused write-back every 5 s, would stop
the machine repeatedly for a card state the guards have already rejected
once, and §4.1 step 8's "no retry inside the driver" is the same rule one
layer down.

**The write-back sequence:** guards 1–5, the write, then the printed lines
of ADR-0059 D8's boot 2. In order:

1. **Guards 3 and 4**, from the samples above (`not-due`), and
   `*medium->generation` still equal to the sampled generation — the machine
   is stopped, so it must be.
2. **Guard 1** (D5): re-mount, re-open the load's path `FA_READ`, `fs_type`
   still `FS_FAT32`, size still 901,120 (`guard1-size`), `fp->dir_sect` equal
   to the load's (`guard1-dir-sect`), and the `f_lseek` walk to
   `min(k × cluster bytes, 901,120)` for k = 1..n yielding the load's
   cluster sequence (`guard1-sequence`; an `f_lseek` failure is
   `guard1-walk`). The walk is read-only and never seeks past the size
   (ADR-0060 S3.7, CVE-2026-6686). Then close.
3. **Open `FA_OPEN_EXISTING | FA_WRITE`.** Its `fp->dir_sect` must equal the
   read object's (`guard2-dir-sect`).
4. **Guard 2's whitelist** is built *before the first byte is written*: the
   load-time data-sector list plus that one directory sector. The directory's
   own cluster is computed from the mounted volume's `database` and `csize`;
   a data-sector list that intersects it refuses the write-back
   (`guard2-dir-cluster`). A `dir_sect` below `database` — impossible on
   FAT32, where the root is in the data area — is refused the same way.
5. **The write:** one `f_write` of 901,120 bytes from the medium, then
   `f_sync`, then `f_close`. **Until the whitelist is armed, and again after
   it is disarmed, the seam refuses every `disk_write`**, so a stray write
   during mount, open, the walk or the load cannot reach the card. Every
   sector of every multi-sector `disk_write` is checked; an LBA outside the
   whitelist is refused at the seam (`guard2-lba`, with the LBA printed) and
   the write-back is abandoned.
6. **Guard 5:** `f_write` must report 901,120 bytes (`short-write`), `f_sync`
   (`sync`) and `f_close` (`close`) must return `FR_OK`. Only then does the
   completion line print.

The SHA-256 printed is of the medium's bytes as written, computed before the
write (the machine is stopped, so they cannot change during it).

**The stage's own wiring, Gate 3 part 4 (I-SD17).** In `ks_on_status`, after
the status line's HAL-side fields and after the t = 60 s D8 block:

- **`am_storage_status` is called at EVERY status**, with `window_open` =
  (`seconds` ≥ 65). The call is unconditional and only the flag moves:
  CONV-SD8 needs a sample at every status to have a *previous* one, so a call
  made only inside the window would make the first eligible status the one
  that starts collecting rather than the one that can act.
- **The t = 60 s status cannot carry a stop**, structurally: 60 < 65, so the
  flag is 0 there. The D8 block and a write-back can never share a status.
- **When it returns 1**: a `"\n"` first, so the status line is not split
  (ADR-0059 D3), then the stop's start is sampled, `am_storage_writeback`
  runs, and **`gov_prime()` alone** resumes — the re-anchor ADR-0059 D3
  ratified. The D8 counters, the resampler window, `d8.valid`, the PWM flags
  and `g_gapo_armed` are not touched.
- **With no diskette** — a refused load, or no card at all — the unit holds
  `not-loaded` and `am_storage_status` returns 0 for ever, so no stop is ever
  taken and the status line is unchanged from today's.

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

**That script is `tools/check_r0463_line_spelling.sh`** (Gate 3 part 3), run
from the host `verify` beside the other R0463 checks. It pins, and fails
loudly on any drift:
1. **The prefix**, `"[R0463] "`, defined exactly once in the tree, as
   `AM_STORAGE_LINE_PREFIX` in `am_storage_rpi4.h` (I-SD12), and spelled as a
   bare literal nowhere else;
2. **the five line shapes of the table above**, as the literal fragments
   `am_storage_rpi4.c` builds them from, each the right number of times;
3. **the 25 storage code spellings**, in this section's order, as
   `am_storage_error_name`'s whole table — no addition, no removal, no
   re-spelling — and the enum's `AM_STORAGE_ERR_COUNT` equal to 25;
4. **the block device's 25 error names** (`am_sd_rpi4_error_name`), which §6's
   error line prints beside a `dev=` code;
5. **that the names live in one place each**: no second spelling of a code in
   any other source file;
6. **the stage's own lines** (I-SD18, Gate 3 part 4), as the literal
   fragments `main.c` builds them from, each the right number of times — the
   pre-touch block, the driver's error line and the insert result. Until this
   part there was no stage, so §6's error line ("*every named error has one
   line, with its code, the step, and the raw register values*") had no code
   to pin: the block device never prints (§1.1), so **only the stage can print
   its 25 error names**, and an unpinned stage would let them drift out of the
   capture Francesco reads.

It refuses to pass vacuously (it reads its inputs and fails if it finds none),
and `AMINDS_CHECK_ROOT` points it at a mutated scratch copy, which is how each
clause is shown to bite.

**The storage unit's lines, fixed at Gate 3 part 2.** The unit formats them
and hands each finished line to the stage's `print` (I-SD10); the `[R0463] `
prefix is the stage's, spelled once there, so these are the remainders:

| when | line |
|---|---|
| each entry, `am_storage_list` | `storage: entry <name> <size>`, and `<name> dir` for a subdirectory |
| the listing's end | `storage: <n> entries in /aminds/disks/` |
| a load completed | `storage: loaded <name> bytes=<n> clusters=<n> sectors=<n> stop=<n>us sha256=<64 hex>` |
| a write-back completed | `storage: written stop=<n>us bytes=<n> fsync=<fr> sha256=<64 hex> generation=<n>` |
| any refusal | `storage: <op> refused <code> fr=<n> dev=<n> lba=<n>`, `<op>` being `list`, `load` or `writeback` |

**The stage's lines, fixed at Gate 3 part 4 (I-SD18).** The stage prepends
`AM_STORAGE_LINE_PREFIX` to every line — the unit's, and its own — and adds a
newline. Its own are:

| when | line |
|---|---|
| the mailbox read-backs (D7.3, D7.4) | `sd: fw=<n> emmc2=<n>Hz measured=<n>Hz power0=<n>`, each value `failed` if its query failed |
| the as-found dump (§3.1), 8 lines of 8 words | `sd: asfound <8 hex byte offset> <8 words, 8 hex each>` |
| the signalling state (D7.2) | `sd: signaling 1v8=<0\|1>` |
| identification completed | `sd: init ok base=<n>Hz mbox=<0\|1> id=<n>Hz data=<n>Hz ver=<n> ocr=<8 hex> rca=<8 hex> us=<n>` |
| any block-device failure (§6's error line) | `sd: <op> refused <name> step=<n> cmd=<n> present=<8 hex> int=<8 hex> resp=<8 hex> reset=<n>`, `<op>` being `init` or `io` |
| the medium inserted | `sd: inserted df0 generation=<n>` |
| the insert refused | `sd: insert refused status=<n>` |

`int` is the `030h` word (Normal Interrupt Status [15:0], Error Interrupt
Status [31:16]) and `reset` is whether the error path's own line reset timed
out — the raw values §6 requires, exactly as `am_sd_rpi4_t.last_error`
records them (I-SD8). **The `io` line is printed after any storage refusal
whose `dev=` is non-zero**, which is how a card error reaches the capture
with its registers rather than as a bare code.

`fr` is FatFs's `FRESULT`, `dev` the block device's own return code and `lba`
the sector a seam refusal or a device error names; each is 0 when it did not
decide the refusal. **The code spellings** (`am_storage_error_name`) are the
closed set of §1.2's return codes: `ok`, `argument`, `mount`, `not-fat32`,
`no-directory`, `directory`, `open`, `size`, `read`, `duplicate-cluster`,
`duplicate-sector`, `list-bound`, `not-loaded`, `not-due`, `guard1-size`,
`guard1-dir-sect`, `guard1-sequence`, `guard1-walk`, `guard2-dir-sect`,
`guard2-dir-cluster`, `guard2-lba`, `write`, `short-write`, `sync`, `close`.

---

## 7. SHA-256

**I-SD15 — one LTO warning, understood and disclosed, not silenced.**
Linking this unit into the Pi 4 image (Gate 3 part 3) makes the LTO stage
emit `am_sha256.c:106: warning: writing 1 byte into a region of size 0
[-Wstringop-overflow=]`, at `am_sha256_init`'s zero-fill loop.
- **It is not an index-bound problem.** That loop's index is bounded by its
  own `for` condition, and `used` is 0..63 by construction everywhere else.
  The message says *region of size 0*: under `-flto` GCC cannot establish
  the size of the object behind the context pointer at that call site.
- **It is the same class as four warnings that pre-date this release**
  (`freestanding.c:164`, `buffer[*count] = c` inlined into `snprintf`),
  which the Pi 4 build has carried since R0123 and which are not
  `-Werror` here.
- **A first repair attempt was made and withdrawn** (2026-09-16): masking
  the four `block[used]` stores. It rested on a wrong reading of the
  message, it did not remove the warning, and it changed the shipped image,
  so it was reverted under §6.5 rather than kept as decoration.
- **Disposition, decided at Gate 4 (2026-09-16): ACCEPTED, with the four that
  pre-date the release. Not silenced, not worked around.** The Gate 4 cross
  build emits five `-Wstringop-overflow=` warnings in all — the four at
  `freestanding.c:164` and this one — and no error; `-Werror` is not in force
  for the cross build.
  - **The analyser's own note is the evidence**, and Gate 3 did not have it.
    It reads *"at offset 64 into destination object 'block' of size 64"*
    (`am_sha256.h:38`). Offset 64 of a 64-byte object is the store the loop's
    own condition `i < AM_SHA256_BLOCK_BYTES` never performs. The four
    pre-existing ones carry the mirror image, *"at offset -1 into destination
    object 'g_dump' of size 512"*: an offset equally impossible. Both are the
    LTO analyser reasoning about a peeled iteration, not a reachable store.
  - **The site moved with the caller, and only with it:** Gate 3 part 3 saw it
    inlined into `am_storage_load`, Gate 4 sees it inlined into
    `am_storage_writeback` (`am_storage_rpi4.c:793`). The code did not change.
  - **Why not repair it:** the one attempt was made and reverted at Gate 3
    because it did not remove the warning and did change the shipped image
    (§6.5). Establishing the object's size at the call site would be code
    written to quiet an analyser, in a unit whose correctness is evidenced
    independently — the NIST vectors and a 901,120-byte `sha256sum`
    comparison, both in `verify`, 157 checks.
  - **It stays registered** (§9), with its trigger unchanged in substance: the
    warning becoming an error, moving to a site the caller does not explain,
    or a SHA-256 vector failing.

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
7. **The storage unit** (`am_storage_rpi4`), driven hosted against §8.2's
   images through a file-backed block device, over ADR-0059 D8's two host
   lists, plus:
   - the load's SHA-256 against `sha256sum` of the same synthetic file;
   - each refusal of §5.1, each guard of §5.2, and the seam refusing an LBA
     outside the armed whitelist **while it is armed** — the test calls
     `disk_write` itself from inside the block device, mid-write-back, which
     is the only way to reach that path without a FatFs defect;
   - after every refusal, the image **byte for byte unchanged**;
   - **guard 5's three branches, `short-write` included (I-SD20, Gate 4).**
     `write` and `sync` are reached by failing the card. A **short write** is
     not: it is `f_write` returning `FR_OK` having written fewer bytes than it
     was handed, which FatFs does in exactly one place — *"Could not allocate
     a new cluster (disk full)"* (`ff.c:4146`). It therefore needs a volume
     with **no free cluster** (the mount reads FSInfo's free count, `ff.c:3659`
     with `FF_FS_NOFSINFO` 0, and `create_chain` returns 0 at once when it is
     zero, `ff.c:1563`) **and** a chain that ends before the file's size. The
     chain break cannot be made before the write-back — guard 1 walks the
     chain and refuses a break it can see, which is guard 1 working — so it is
     made **mid-write, from inside the block device**, at a cluster far enough
     down that its FAT sector is not the one FatFs holds in its single window.
     Both edits are raw bytes, never through FatFs (ADR-0059 D8). What is
     asserted is D5 item 5: the named refusal, its printed line, **no**
     completion line, and every sector the abandoned write touched still
     inside the whitelist — the registered crash window, seen;
   - after a completed write-back, the file extracted with `mcopy` equal to
     the medium, and `fsck.fat -n` clean;
   - the test's own FAT parser, independent of FatFs, reading the BPB, the
     chain and the directory entry, so that the corruptions it makes and the
     preconditions it asserts (a fragmented chain, a directory spanning two
     clusters) do not depend on the library under test.

   **The wait hook is not among them:** ADR-0059 D3's hook lives in
   `am_sd_rpi4` (§2 item 2), which this unit reaches only through the
   injected block device, so the storage unit has no hook cadence of its own
   to check.

8. **The wait hook's default (I-SD14),** in `test_sd_rpi4.c` beside item 4's
   cadence checks: with no hook installed, identification and a multi-block
   read and write all complete, and the driver's poll and block counts are the
   ones item 4 measured with a hook installed — the hook's absence changes no
   loop. Installing a hook and then uninstalling it with `NULL` returns the
   unit to that default, and no call arrives afterwards.
9. **The spelling check** (§6) is registered in `verify`, and each of its
   clauses is shown to bite against a mutated copy. **The demonstration is
   committed at Gate 4** as `tests/host/check_r0463_clauses_bite.sh`, which
   mutates a scratch copy — never a tracked file — and fails unless the check
   fails; it asserts first that the **unmutated** copy passes, so a clause that
   fails for an unrelated reason cannot be mistaken for one that bit.
10. **The image carries the storage path (I-SD13).** Nothing calls the unit
    until the wiring release, so the `-flto` link may drop it and leave
    ADR-0059 D3's boot-image clause guarding an absent path. The Pi 4 build
    therefore **keeps the unit on purpose**, by naming the storage entry
    points as link-time undefined symbols (`-Wl,--undefined=`) rather than by
    a call that does not exist yet, and `tools/check_rpi4_boot_image.sh`
    asserts every one of them is defined in the linked ELF. A retention that
    silently stops working must fail the cross `verify`, not ship an image
    without a storage path.
    - **What is not in the image at this part**: the block device
      (`am_sd_rpi4.c`) and the SHA-256's only other caller. The storage unit,
      `am_sha256.c` and the vendored FatFs are linked; `am_sd_rpi4.c` enters
      with the stage that reads the mailbox clock and hands it in (§1.1), so
      its freestanding compilation stays covered by
      `tools/check_rpi4_driver_syntax.sh`.
    - **At Gate 3 part 4 `am_sd_rpi4.c` entered the image**, with that stage,
      and its six entry points joined the retention list and the check — the
      same eleven symbols are now asserted on every image. **The retention
      stays**, and I-SD13 with it, for a reason part 3 could not have stated:
      the stage lives behind `AMINDS_KICKSTART`, so in **every other
      configuration** there is still no caller and the link is still entitled
      to discard the path. One list asserted on every image beats a clause
      that means different things in different builds.
    - **Measured again at part 4, not assumed** (part 3's own method): built
      without the retention, the default image defines **none** of the eleven
      symbols and falls from **614,764 to 566,328 bytes**. The retention is
      still load-bearing. For `am_sd_rpi4_set_wait_hook` — which the R0438
      audio stage calls outside `AMINDS_KICKSTART` — the absence is LTO
      inlining a two-assignment setter rather than a dropped path; for the
      other ten it is the path itself going.

14. **The stage's code is compiled** (Gate 3 part 4). `main.c`'s Kickstart
    half is behind `#ifdef AMINDS_KICKSTART`, which only a cross build
    configured with the Kickstart ROM defines — so until this part **no check
    in `verify` compiled it at all**, this release's two stop points included,
    and a typo in them would have surfaced first in Francesco's own image
    build on the day of a sitting. `tools/check_rpi4_driver_syntax.sh` now
    syntax-checks `main.c` a second time with the macro defined. It compiles
    no ROM and needs none: the ROM's bytes reach the image through `guest.c`'s
    generated header, never through `main.c`.

11. **The medium adapter over the ratified type (I-SD10).** The storage suite
    drives the unit through an `am_storage_medium_view_t` built over a **real
    `am_disk_medium_t`** — `medium.bytes`, `&medium.generation`, and a thunk
    standing for `am_machine_disk_writes_quiet` — and the load, the hash, the
    refusal-zeroing and a completed write-back behave exactly as with the
    array-backed view. The three assignments the stage makes are then
    exercised code, not a claim in a comment.
12. **The status window as the stage drives it (I-SD17).** A run of statuses
    at t = 55, 60, 65 and 70 s, with `window_open` = (t ≥ 65) supplied exactly
    as `ks_on_status` computes it: no write-back is due at 55 or at 60 even
    with two quiet samples and a changed indicator, and one is due at the
    first status from 65 s whose pair qualifies.
13. **The stage's structure**, in `tools/check_rpi4_boot_image.sh`, because
    `main.c` cannot be linked hosted (it is freestanding and MMIO-bound, which
    is why `tools/check_rpi4_driver_syntax.sh` only syntax-checks it):
    - `am_storage_load` is called inside `ks_on_start` and **before**
      `gov_prime()` (ADR-0059 D3);
    - `am_storage_writeback` appears in `ks_on_status` and nowhere else, and
      the stage's window constant is 65;
    - `am_sd_rpi4_set_wait_hook` is installed beside the other two hook
      installs (D3 item 2);
    - the linked ELF defines the storage entry points **and** the block
      device's, so "the driver entered the image" is asserted, not assumed.

    **Each clause is shown to bite** — at Gate 4 by the same committed harness
    item 9 names, which carries these four mutations and two more (the audio
    path making a storage call, and a print inside the block device) — against
    a mutated scratch copy, as part 3's spelling check was: the load deleted
    from `ks_on_start`, the load
    moved *after* `gov_prime()`, the window lowered to 55 s, and the wait-hook
    install removed — four mutations, four distinct failures, and the
    unmutated copy passing. The new spelling clauses were shown the same way:
    a stage line re-spelled, a field dropped from the error line, and the
    driver's names printed by a second hand instead of
    `am_sd_rpi4_error_name`.

### 8.2 Host images

- **FAT images:** built with Debian's **dosfstools 4.2-1.2**
  (`/usr/sbin/mkfs.fat`, `/usr/sbin/fsck.fat`) and **mtools 4.0.48-1**
  (`mpartition`, `mmd`, `mcopy`, `mdir`), the versions installed on the
  development host on 2026-09-16 — the hand-off Francesco discharged
  (Register). The tools are **pinned**: the generator refuses a different
  version rather than building an image whose layout was not the one these
  tests were written against.
- **They are built at test time, into the build tree**, by the committed
  generator `tests/host/make_storage_images.sh`, and are never committed:
  three images, an MBR-partitioned FAT32 one (`mpartition -I -c`, then
  `mkfs.fat -F 32 -s 1 --offset`), a fragmented variant of it, and a FAT16
  one that must be refused. **If a tool is missing the test FAILS**, loudly;
  it never skips.
- **The files in them are synthetic**, generated by the test itself, with
  every 512-byte sector distinct so that a mis-mapped sector cannot pass
  unnoticed. No ADF and no ROM ever takes part.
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

**I-SD21 — the mutation harness is run by hand, and why.**
`tests/host/check_r0463_clauses_bite.sh` is what makes §8.1 items 9 and 13's
*"shown to bite"* repeatable: it mutates a scratch copy of the tree and fails
unless the check under test fails. It is **not** wired into `verify`, and that
is a decision, not an omission:

- its boot-image half needs the **cross binutils** (`aarch64-none-elf-objdump`,
  `-nm`, `-readelf`), which are not on the host `PATH`; without them it
  reports those six mutations as **skipped** rather than passing them
  silently, but a `verify` that silently exercises eight of fourteen clauses
  would be worse than one that does not run it at all;
- it needs a cross-built ELF and `kernel8.img`, which the host `verify` does
  not produce.

**Run at Gate 5 and at any change to the checks it exercises**, with the
toolchain named explicitly:

```
RPI4_OBJDUMP=<toolchain>/aarch64-none-elf-objdump \
RPI4_NM=<toolchain>/aarch64-none-elf-nm \
RPI4_READELF=<toolchain>/aarch64-none-elf-readelf \
bash releases/R0463_SD_Storage_Path/tests/host/check_r0463_clauses_bite.sh \
     <scratch-dir> <elf> <kernel8.img>
```

**Last full run, 2026-09-16 by the session:** 36 s, **14 mutations, 14
distinct failures**, the unmutated copy passing both checks first.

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
| I-SD10: the storage unit takes the medium as a caller-supplied view (bytes, generation, writes-quiet), plus a print, a clock and the stop's start, instead of §1.2's original three-argument sketch (§1.2). **Checked against ratified ADR-0061 at Gate 3 part 4 and kept**: the view cannot be the medium, because writes-quiet is the machine's entry (D5.4), not a medium field; the adapter is exercised by §8.1 item 11 over a real `am_disk_medium_t` | interpretation | Platform Input | ADR-0061 changing `am_disk_medium_t`'s field set, or moving the writes-quiet query onto the medium |
| I-SD16: the stage's load sequence inside `ks_on_start` — the stop's start first, the mailbox read-backs, the as-found dump, init, list, load, insert — and a refusal at any step leaving the machine with NO diskette and the stage running (§5.1) | interpretation | Platform Input | a board boot where continuing without a diskette is the wrong answer; Francesco wanting a halt instead |
| `Wb13_1.adf`, the image the Kickstart stage loads, spelled once in the stage (ADR-0059 D8 boot 1) | convention | Francesco | his wanting another image; the swap release, which makes the name a runtime choice |
| I-SD17: `am_storage_status` called at EVERY status with `window_open` = (t ≥ 65 s), so CONV-SD8 always has a previous sample and the t = 60 s D8 status can never carry a stop; `gov_prime()` alone resumes (§5.2) | interpretation | Platform Input | an ADR-0056 D8 change to the run end; a write-back observed inside the D8 window |
| I-SD18: the stage's own printed lines — the pre-touch block, the driver's error line with its raw registers, the insert result — pinned by the spelling check, since the block device never prints and only the stage can spell its 25 error names (§6) | interpretation | Platform Input | a capture line Francesco cannot read; a driver error name reaching a capture from anywhere else |
| I-SD11: a refused load leaves the medium's bytes zeroed; the write-back mark moves on every attempt, refused or completed, so a refusal is not retried until the guest changes the medium again (§5.1, §5.2) | interpretation | Platform Input | a write-back refused on the board and a guest change lost because no later attempt was made; ADR-0061's insert moving the generation after the load |
| I-SD12: the `[R0463] ` prefix is authored once as `AM_STORAGE_LINE_PREFIX` in `am_storage_rpi4.h`, not in the stage that does not exist yet (§1.2, §6) | interpretation | Platform Input | the wiring release preferring to author it in the stage; a printed line not starting with it |
| I-SD13: the image keeps the storage path by `-Wl,--undefined=`, asserted in the boot-image check. **Gate 3 part 4**: the block device's six entry points joined the list (eleven in all), and the retention STAYS — the Kickstart image now calls them for real, but the stage is behind `AMINDS_KICKSTART` and every other image still has no caller (§8.1 item 10) | interpretation | Platform Input | the stage ceasing to be conditional, which would make the retention unnecessary in every image; a linker that keeps or drops it differently |
| I-SD19: `main.c`'s Kickstart half, this release's two stop points included, was compiled by no check in `verify` until Gate 3 part 4 added a second syntax pass with `AMINDS_KICKSTART` defined (§8.1 item 14) | interpretation | Platform Input | a Kickstart-only defect still reaching a board sitting; the stage ceasing to be conditional |
| I-SD14: the wait hook is unset by default and unset is a no-op, never a skipped poll; NULL uninstalls (§1.1, §8.1 item 8) | interpretation | Platform Input | the stage installing the drain and D7.6 measuring the hook interval |
| I-SD8: interface additions beyond §1.1's four functions (the port, the mailbox clock as input, the dump, `last_error`, the divider, the names, the argument checks) | interface | Platform Input | the stage (Gate 3 part 2) needing a seam these do not give, or a print or mailbox call needed inside the unit |
| dosfstools and mtools on the development host | discharged | Francesco | installed and verified 2026-09-16: dosfstools 4.2-1.2, mtools 4.0.48-1 (§8.2); the generator pins both versions |
| NIST SHA-256 example values fetched and pinned | discharged | R0463 Gate 3 part 1 (`4c00a854`) | pinned in `docs/sources/nist_sha256_example_values_identity.txt`, checked by `tests/host/test_sha256.c` |
| OCR 3.2–3.4 V bits, command response types and register bit fields transcribed with section numbers | discharged | R0463 Gate 3 part 1 (`4c00a854`) | transcribed in `src/hal/rpi4/am_sd_rpi4.h`, a section beside each constant; card-status E-bit mask added at this amendment |
| ADR-0059 Register, "Storage wait-hook setter and boot-image check clause" | discharged | R0463 Gate 3 parts 1 and 3 | the setter and its no-op default ship in `am_sd_rpi4.c` (part 1) with §8.1 item 8's host criterion (part 3); the boot-image clause is `tools/check_rpi4_boot_image.sh`'s audio-path storage clause (part 1) plus the retention clause of §8.1 item 10 (part 3), which is what makes it non-vacuous. The ADR's own row moves at Gate 5 |
| ADR-0059 Register, "Confinement check and the `f_*` call and open-mode check" | discharged | R0463 Gate 3 parts 1 and 2 | `tests/check_storage_confinement.sh` and `tests/check_fatfs_call_sites.sh`, both in the host `verify`; part 3 adds no clause to either |
| I-SD15: one LTO `-Wstringop-overflow` at `am_sha256.c:106`, of the same class as four that pre-date the release; disclosed, not silenced. **DECIDED at Gate 4: accepted with the other four**, on the analyser's own note (*"at offset 64 into destination object 'block' of size 64"* — the store the loop's `i < 64` never makes; the four pre-existing ones read *"at offset -1"*). Five such warnings in the cross build, no error | disclosure | Platform Input | the warning becoming an error; its site moving to one the caller does not explain; a SHA-256 vector failing |
| I-SD20: guard 5's `short-write` branch is reachable only as FatFs reaches it — no free cluster (FSInfo's count, `ff.c:3659`/`:1563`) **and** a chain that ends before the size, the break made mid-write because guard 1 refuses one it can see (§8.1 item 7) | interpretation | Platform Input | FatFs changing where it stops short; a `short-write` reported on the board, which would mean a card with no free cluster and a chain lost under a live write |
| **D7.6's hook-interval reading is available for the WRITE-BACK stop only.** The interval between hook calls is what `max_drain_gap_us` on the 5 s status line measures (`am_audio_rpi4.c:479`, `:514`), so the write-back's longest gap is read from the status after it. **The LOAD stop's is not readable**: `ks_on_start` calls `am_audio_rpi4_reset_counters` immediately after the load (`main.c:1326-1329`), and R0447's re-arm zeroes it again ~1 s in, so the load stop's gaps are erased before any line prints them. Found at Gate 4; not repaired here (§6.5 — it is a change to a ratified instrument's arming) | disclosure | Platform Input | Francesco needing the load stop's hook interval against D7.6's 144 µs bound; a starvation heard during the load stop |
| I-SD21: the mutation harness runs by hand, not in `verify` (it needs the cross binutils and a cross-built image; it skips rather than silently passes) | interpretation | R0463 | a change to `check_r0463_line_spelling.sh` or to `check_rpi4_boot_image.sh`'s stage clauses without a full 14-mutation run; or the cross binutils becoming available to `verify` |
