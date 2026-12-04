# R0578 Gate 0 - the dependency analysis, the scope options, the RP2040-path question and the model decision

Date 2026-12-03. Companion of `research.md` (its section numbers are cited as "R n.m"). Model in force at Gate 0: Sonnet 5.5; the decision of section 5 is the one Gate Model Policy decision of this release
(CONCURRENT_RELEASE_PROTOCOL.md rules 10-14), made once, here.

## 1. Foundation (rule 3, "Freeze Before Progress")

R0578 builds only on frozen, merged releases: R0574 (mouse and joystick on core 3, FROZEN 2026-12-01), R0576 (every standard pad, the OR of the pool, FROZEN 2026-12-01), R0577 (the default switch, FROZEN 2026-12-02), R0573 (the virtual
wire), R0471 (the pointing model, ADR-0034 A1), R0520-R0522 (the models at the barrier, the hash), R0564 (the HOST type: the last wire amendment). None is unfrozen [REPO CLAUDE.md item 1].
It introduces genuinely new architecture and new state (section 5), so it is a SINGLETON release, never a batch member (rule 3, rule 12). R0561 (SIMD Paths, the lazy CIA, held, needs a rebase) is not a foundation.

## 2. The regions R0578 would touch (declared at Gate 0, EXPECTED; Gate 1 declares the exact lines)

| region | why | file (REPO) |
|---|---|---|
| the pointing model: a second switch word, per-port ownership of the first port, the presentation of a switch on port 0, the hash fold | R 2.3-2.6 | `include/aminds/am_pointing_model.h`, `src/machine/am_pointing_model.c` |
| the wire: how a second player is spelled (a type, an ARG bit, a DEV_STATUS bit), the validity bound, the contract text, ADR-0034 amendment | R 2.1, R 4.4 | `include/aminds/am_packet.h`, `docs/adr/packet_contract_rp2040_pi.md`, `docs/adr/0034-*.md`, new ADR amendments |
| the bridge: the new frame to a pointing event; the SEQ-gap clear for the second word | R 2.2 | `src/hal/am_input_bridge.c`, `include/aminds/am_input_bridge.h` |
| the input port: the recovery's third device, the queue's event | R 2.8 | `src/hal/am_input_port.c`, `include/aminds/am_input_port.h` |
| the F12 menu's copy of the wire words | R 2.7 | `src/hal/rpi4/am_disk_menu.c`, `am_disk_menu.h` |
| core 3's glue: per-device identity of a pad, the assignment of players, the second combined word and its deferral, the mouse-presence dependency | R 3.1-3.5 | `src/hal/rpi4/usb_ptr.c`, `usb_host.h` (`usbh_ptr_t`), `usb_cells.h`, the K lists (ADR-0090 A5.3 and a new amendment) |
| the board's model binding | R 2.3 | `src/hal/rpi4/main.c` (the bind call at 2804-2807), `kbd_input.c` |
| the input record and the exporter's event kinds, IF a new kind is chosen | R 2.9 | `include/aminds/am_input_record.h`, `tools/refexport/refexport.c` |
| the build: the option for the whole (off by default as U8 requires of every USB addition before P6; here the shipped default switch is already made, so the option's default is a question for Gate 1) and the hash-coverage table | R 2.6 | `src/hal/rpi4/CMakeLists.txt`, `CMakeLists.txt`, `tests/check_hash_coverage.sh` |
| the RP2040 firmware, ONLY if his answer to Domanda 1 is "also the Pico" | R 4 | `firmware/rp2040/src/main.c` |
| tests (this release's own `tests/`, not appended to another's) | | `releases/R0578_USB_Two_Players/tests/` |

Overlap check against what is open: R0561 (held, on `r0561-gate3`) changes `include/aminds/am_chipset.h`, `include/aminds/am_cia.h`, `CMakeLists.txt` and a test `tests/host/test_input_port.c`
(`git diff --stat main...r0561-gate3`, read 2026-12-03). R0578 does not touch `am_chipset.h` or `am_cia.h`; `CMakeLists.txt` and the input-port tests are ADJACENT, not disjoint by declaration. Not a batch (R0578 is a
singleton) and integration into `main` is serial (rule 4), so the overlap is a rebase cost and not a conflict of declared regions; recorded so that whoever integrates second re-reads it.
Governance finding (R 2.3, 2.6): the Native USB milestone's constraints say "No machine code, no device added ... nothing enters `src/machine/`. The Frozen Reference and the Oracle are not touched" [REPO
NATIVE_USB_INPUT_MILESTONE_STATE.md:55]. A change to `am_pointing_model.c` is a change under `src/machine/`. The pointing model is a HAL-side model at the barrier (ADR-0068) and not the Frozen Reference or the Oracle, so the Oracle's
instrument is untouched, but the first sentence is violated by letter. This is the reason, with the coordinator's own note, that R0578 is expected to be re-homed to SIMD Paths' register like R0565
(ASSUMPTION, pending his closure-audit answer on the Native USB milestone; if he re-homes it elsewhere or keeps it, the Release Document's milestone line is the only thing that changes).

## 3. The scope options (what the release could be; his decisions are in `domanda.txt`)

S0 - one player (today). Not an option of this release; the baseline R0577 ships. Listed so the cost of every other row is read against it.
S1 - two players on the native USB image only (the shipped image `kernel8-r0577-shipped.img`). The Pico image keeps its one-joystick behaviour. The wire is extended INSIDE the native image's own stream; the consumer (bridge,
     port, model, menu) is shared with the Pico image's build and so is changed, with the Pico image tested to be unchanged in behaviour when it is built from the same consumer (a T-ID obligation).
S2 - two players on both images. The firmware gains a second pad map and tracker and a way to say "player 2"; the RP2040 is reflashed by him (a step on his hardware, ADR-0086 line 357); the contract change meets the
     old-bridge rule (R 4.4) with the firmware and the Pi image shipping together. Contradicts "the RP2040 is never reflashed in this milestone" [REPO NATIVE_USB_INPUT_MILESTONE_STATE.md:60] unless that line falls with the re-homing.
S3 - S1 now, S2 as a later release of its own if he wants it. Same work as S1; the contract's form is chosen at Gate 1 so as not to close S2 (the spelling is shared either way).
(Rejected without a question, [INF], recorded so it is not reinvented: driving the first port's pad through the MOUSE path - quadrature steps on `PTR_DX/PTR_DY` - because Table 8-3 gives the joystick's encoding of the
counters' low bits and a pad's absolute state cannot be written as mouse deltas without inventing steps [AHRM node0183; R 2.4-2.5].)

### 3.1 Design alternatives for Gate 1 (not his questions; each is a thing he would not recognise or choose)
D-a. WHERE THE PLAYER IS DECIDED: (i) on core 3, the wire carrying a player number in every switch frame (the model stays a dumb consumer; the decision is in the recorded events, R 5.8); (ii) in the model, from the
     DEV_STATUS pointing-attached flag (which "gates nothing" by ratified rule, am_pointing_model.c:305-311: it would change that rule). Leaning (i), [INF], for replay and for the ratified rule.
D-b. THE WIRE'S SPELLING: a new type, an ARG bit, a DEV_STATUS bit (R 4.4 gives the three and the old-consumer effect of each).
D-c. THE UNIT OF A PLAYER: device (not interface); core 3 must know which pad slot belongs to which device (R 3.2).
D-d. THE MODEL: per-port owner with `sw[2]` and presentation of a switch on either port, or a second model object (rejected by am_pointing_model.h:14-18: one model owns both ports and the pot register).
D-e. THE HASH: conditional fold or a hashed member on every image (R 2.6); the exclusions table; the T-ID obligations.
D-f. THE OPTION: whether the new code rides the existing USB options or has its own, and its default.

## 4. The RP2040-path question (put to him as Domanda 1; not decided here)
Facts for it: the shipped image is the native one (R0577; CLAUDE.md item 1); the Pico image `kernel8-r0575-shipped.img` is the rollback and ships one joystick; the firmware's single pad map (R 4.1); the milestone line "never
reflashed" (R 4.2); flashing is his step; the consumer code is shared (R 4.3), so S1 changes code that the Pico image's build also compiles, which must be shown to leave that image's behaviour as it is.
Recommended in the question: S1 (native only), because it is the image he uses, it needs no flash and leaves the rollback exactly as it is; the cost is that the rollback image keeps one player.

## 5. The model decision (rules 10-14), made once
DECISION: ESCALATE. Gate 2 (Architecture Review, blind, `gate-architecture-review`) and Gate 3 (`gate-new-mechanism-implementation`) run on **Opus**; Gates 0, 1 and 5 stay on Sonnet (rule 13). No further escalation is pre-decided: Fable only
for a Gate 3 or Gate 4 finding of the kind rule 13's second bullet names, recorded when it occurs (rule 14). If the model cannot be arranged through the three autonomous channels, the gap is stated in the artifact and the work continues on the model in force
(CLAUDE.md "Model changes are never a reason to stop").
REASON (the finding of rule 13: "genuinely new architecture or new CPU state"), each point cited:
 (1) A second device role on the shared wire: the contract has one switch device and one SW_STATE word [REPO packet_contract_rp2040_pi.md:40; am_packet.h:49-50]; R0576's research already classed "a second port for a
     second joystick" as "CHANGES THE PACKET CONTRACT shared with the Pico: new architecture, would escalate (rule 13)" [REPO releases/R0576_USB_Other_Pads/docs/gate0_research.md 7.6, 9 (3)], and ADR-0093 A2 records "a second switch port stays
     impossible without a change of the packet contract" [REPO docs/adr/0093-native-usb-keyboard.md:885].
 (2) New state in a model under the scanline contract: the pointing model gains a second switch word and a per-port owner; its presentation of the first port changes from "always the pointing device's" to "whoever owns it" (R 2.5);
     the barrier hash and the hash-coverage guard change (R 2.6). The model is machine-facing state that the Oracle's instrument measures guest-visibly (R 5.8).
 (3) A cross-tracker dependency on core 3 with the K range's no-static-storage rule: the pad assignment depends on the mouse tracker's count and on device identity (R 3.2, 3.3, 3.4); R0576's own Gate 1 found "new architecture" for a smaller
     step of the same kind (a per-pad pool) and its Gate 2 ran on Opus [REPO R0576_USB_Other_Pads.md line 11].
 (4) Four more places keep per-device state keyed by "pointing or switch" and each needs a third class (the port's `dev_pending`, the menu's `sw_wire`, the bridge's clear, the record) (R 2.2, 2.7-2.9): a blast radius larger than any single USB
     release since R0574.
WHAT WOULD NOT ESCALATE: nothing among S1-S3; S0 is no release. (If his answer to Domanda 1 were the Pico too, Gate 2 additionally reviews a firmware change, same model.)
Recorded deviation: none. Note: the Gate 0 text was written under the identity Sonnet 5.5 as the session reports it; the Co-Authored-By trailer of the commit is the coordinator's instruction (Opus 5.5) and is not a statement about which model wrote this Gate.

## 6. What Gate 1 must produce (so the escalation is not open-ended)
The specification with the wire's spelling (D-b) and the arbitration's place (D-a) argued from the numbers of R 4.4 and R 5.8; the exact regions; the tests first (T-ID for the options off and on with one pad; a model test with both ports owned
in each combination; the F12 menu with two held words; the SEQ-gap recovery for both words; the unplug and mouse-plug transitions of R 5.2-5.3); the sitting plan (S5: two pads, with and without the mouse; rule L) and its run sheet in Italian; the question
check for each question put to him; the ADR amendments drafted (ADR-0034 and the contract, ADR-0090 for the K list, ADR-0093) for a blind Gate 2.
