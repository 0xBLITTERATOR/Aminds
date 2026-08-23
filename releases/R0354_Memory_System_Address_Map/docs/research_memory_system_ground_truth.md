# Memory System — Research: the Ground Truth for the A500 OCS Address Map

**Release:** R0354_Memory_System_Address_Map (milestone-opening release)
**Phase:** Research (Roadmap §6 — no Gates, no Freeze; feeds the
architecture design and ADR-0016)
**Date:** 2026-08-24
**Configured model (No Magic, §7.2):** session `claude-fable-5[1m]`
(Francesco's CLI choice); no milestone pin (Machine Timing's override is
closed); Gate Model Policy ordinary rules apply from Gate 0 on.

## 1. Sources consulted, and how

| # | Source | Form consulted |
|---|---|---|
| S1 | Commodore **Amiga Hardware Reference Manual** (AHRM), 3rd ed. | Same HTML conversion as R0325 (amigadev.elowar.com, fetched with `curl -k`; the host's WebFetch rejects the site's certificate). Nodes: **00D3** (Appendix D, A1000/A500/A2000 memory map), **0171** (Ch. 7, Reset and Early Startup Operation), **012E/012F** (Appendix F, 8520 CIA address maps and register map — fetched THIS session), **0060** (Appendix B, register summary in address order — fetched this session), **0005** (Ch. 1, Amiga Memory System — R0325's F-8), **01CB/01ED** (Glossary: Chip RAM, Fast RAM). |
| S2 | Motorola **M68000 User's Manual**, 9th ed. | `um.txt`, the same pre-extracted text as R0325 (the PRM-encrypted / UM-substitution disclosure of R0324/R0325 applies and is restated). |
| — | Amiga schematics / Kickstart disassemblies / emulator sources | **Not consulted.** Mirror behaviour, open-bus values and partial-decode aliases are common knowledge in the community precisely BECAUSE they come from schematics and probing, not from the AHRM; per §6.4 they enter this record only as H-items, never as facts. |

Scratchpad copies at `<session>/scratchpad/ahrm/`; quotations below are
verbatim from the fetched nodes.

## 2. Findings

### F-M1. The A500 memory map (AHRM Appendix D, node00D3 — verbatim)

| Address range | Description (AHRM's own words, abridged) |
|---|---|
| 00 0000 – 03 FFFF | 256K Chip RAM (1st 256K for A500/A2000) |
| 04 0000 – 07 FFFF | 256K bytes of Chip RAM (2nd 256K for A500/A2000) |
| 08 0000 – 0F FFFF | 512K Extended chip RAM (to 1 MB for A2000) |
| 10 0000 – 1F FFFF | Reserved. Do not use. |
| 20 0000 – 9F FFFF | Primary 8 MB Auto-config space |
| A0 0000 – BE FFFF | Reserved. Do not use. |
| BF D000 – BF DF00 | 8520-B (access at even-byte addresses only) |
| BF E001 – BF EF01 | 8520-A (access at odd-byte addresses only) |
| C0 0000 – D7 FFFF | Internal expansion (slow) memory (on some systems) |
| D8 0000 – DB FFFF | Reserved. Do not use. |
| DC 0000 – DC FFFF | Real time clock (not accessible on all systems) |
| DF F000 – DF FFFF | Chip registers. See Appendix A and Appendix B |
| E0 0000 – E7 FFFF | Reserved. Do not use. |
| E8 0000 – E8 FFFF | Auto-config space (boards appear here first) |
| E9 0000 – EF FFFF | Secondary auto-config space |
| F0 0000 – FB FFFF | Reserved. Do not use. |
| FC 0000 – FF FFFF | 256K System ROM |

The 8520 note: "The underlined digit chooses which of the 16 internal
registers of the 8520 is to be accessed" — i.e. the CIA register-select
lines are address bits within the printed windows (RS3–RS0 per
node012F's register map).

### F-M2. The reset overlay (AHRM Ch. 7, node0171 — verbatim quotes)

> "When the Amiga is turned on or externally reset, the memory map is
> in a special state. An additional copy of the system ROM responds
> starting at memory location $00000000. The system RAM that would
> normally be located at this address is not available. On some Amiga
> models, portions of the RAM still respond. On other models, no RAM
> responds. **Software must assume that memory is not available.** The
> OVL bit in one of the 8520 Chips disables the overlay."

> "The Amiga System ROM contains an ID code as the first word. The
> second word of the ROM contains a JMP instruction ($4ef9). The next
> two words are used as the initial program counter by the 680x0
> processor."

> "The 68000 RESET instruction works much like external reset or power
> on. All memory and AUTOCONFIG cards disappear, and the ROM image
> appears at location $00000000. The difference is that the CPU
> continues execution with the next instruction."

Three architectural facts follow: (1) at machine reset the CPU's vector
fetches from $0/$4 read **ROM**, and historically the fetched "SSP" is
the ROM's ID-word/JMP pair while the fetched PC is the ROM entry point;
(2) the overlay is **disabled by software** through a CIA bit, i.e. its
clearing belongs to the future CIA work — but the overlay **state and
decode** belong to Memory; (3) the **RESET instruction re-asserts the
overlay** — a memory-visibility side effect `handle_reset` does not
perform today (registered as this milestone's obligation).

### F-M3. The OVL bit's location (AHRM Appendix F, node012E — verbatim)

CIAA address map: `BFE001 pra /FIR1 /FIR0 /RDY /TK0 /WPRO /CHNG /LED
OVL` — **OVL is bit 0 of CIAA's peripheral register A at $BFE001**.
CIAA occupies odd byte addresses from $BFE001; CIAB even byte addresses
from $BFD000. Each 8520 exposes 16 registers selected by RS3–RS0
(node012F). This closes node0171's "See Appendix F" pointer; the
mechanism's implementation is still CIA-milestone work.

### F-M4. Region timing classes (R0325's F-8, node0005 — restated)

> "When using ROM or external memory, also known as Fast memory, the
> 680x0 always runs at full speed. [...] Since slow memory is arbitrated
> by the same gate that controls Chip memory, the custom chips can
> block processor access to slow memory."

So the class set is: **arbitrated** (chip RAM, slow RAM, and — being on
the chip bus — the custom registers) versus **never stalled by DMA**
(ROM, fast). H-4 (whether ROM/fast accesses still align to even slots)
was left open at R0325 and falls due HERE.

### F-M5. The address bus is 24 bits (UM, verbatim)

> "the MC68000 can directly access 16 Mbytes (24-bit address)" ...
> "Address Bus (A23–A1): This 23-bit, unidirectional, three-state bus
> is capable of addressing 16 Mbytes of data."

The map's domain is the 16 MB space; the CPU emits 24-bit addresses
(internally 32-bit values — the upper byte does not reach the bus).
Note A0 does not exist as a pin (byte selection is UDS/LDS) — relevant
context for the CIA odd/even byte windows.

### F-M6. Chip registers window (node00D3 + Appendix B, node0060)

$DFF000–$DFFFFF is "Chip registers"; Appendix B (fetched, 33 KB) is
the per-register address list (DFF000 BLTDDAT, DFF002 DMACONR, ... —
custom chip behaviour is the Custom Chipset milestone's). For THIS
milestone only the window's existence, its class (chip bus —
arbitrated), and its routing seam matter.

## 3. Hypotheses register (Manifest §6.4)

| ID | Question | Convention adopted (proposed) | Verification trigger |
|---|---|---|---|
| **H-4** (inherited, falls due now) | Are ROM/fast accesses phase-aligned to even slots or genuinely unconditioned? AHRM says only "always runs at full speed". | ROM (and future fast) accesses are **unconditioned**: no slot-eligibility test, each word cycle costs the 68000's own 4 clocks = 2 CCK, no parity wait. | Bus-trace evidence (Visual68000 track); revisit if Historical Validation shows ROM-fetch phase effects. |
| **H-M1** | What does a read of unmapped/reserved space return on an A500, and what does a write do? The AHRM says only "Reserved. Do not use." (The community's "open bus" lore comes from probing, not from these sources.) | Reads of unmapped space return **$0000 per word** ($00 per byte); writes are **ignored**; both are timed as unconditioned cycles. Disclosed as a convention wherever published. | Hardware evidence on the physical A500-class target, or Historical Validation failures attributable to memory sizing/probing. |
| **H-M2** | Do chip RAM / CIA / register windows MIRROR across their reserved neighbourhoods (partial address decode)? Known to exist on real boards via schematics — not in the sources consulted. | **No mirrors are modelled.** Documented windows respond; everything else follows H-M1. | Schematics admitted as a source by Francesco, hardware probing on the target, or Historical Validation. |
| **H-M3** | What do reads/writes to the not-yet-implemented device windows (CIA, custom registers, RTC, autoconfig) do before their milestones? | The windows exist as **named region classes** routed to placeholder behaviour = H-M1's convention (reads $0000, writes ignored), each disclosed; their timing class per F-M4 (custom registers arbitrated; CIA — see H-M4). | Each window's own milestone (Custom Chipset: DFF000 and CIAs; expansion work: autoconfig). |
| **H-M4** | CIA access timing: real 8520 cycles are E-clock-synchronised (VPA — the same physics as H-6's IACK). No E-clock model exists yet. | CIA-window accesses are timed as **unconditioned 2-CCK cycles** until the E-clock model arrives. | The CIA/Paula work that builds the E clock (the same trigger already recorded for H-6/X-C7). |
| **H-M5** | Writes to ROM: ignored on real hardware? (Believed, but the fetched nodes do not say it.) | Writes to the ROM window are **ignored**, disclosed. | Hardware evidence or an AHRM/schematic source statement. |
| **H-M6** | Overlay decode width: "an additional copy of the system ROM responds starting at $00000000" — over exactly which range? | The overlay maps the **256 KB ROM image at $000000–$03FFFF once** (no repetition), while it is asserted; reads beyond it follow the underlying map. Writes under overlay: RAM "not available" → ignored (F-M2's "must assume not available"). | Same as H-M2 (decode detail is board-level). |

## 4. Configuration decision reserved to Francesco

The map's **population** is machine configuration (§10.2/§15.2), not
architecture. Provisional default proposed for the reference A500
(overturnable in one line, the PAL precedent): **512 KB chip RAM; no
slow RAM; 256 KB ROM window; RTC absent; autoconfig empty.** Slow-RAM
presence/size becomes an explicit init parameter when machine profiles
arrive.

## 5. What the findings imply (summary for the architecture step)

1. The interim 1 KB store (ADR-0005) is replaced by a **region-decoded
   map** over the 24-bit space: ordered, non-overlapping windows, each
   with a class (storage / rom / device-placeholder / unmapped) and a
   timing class (arbitrated / unconditioned) that Memory passes to the
   bus per cycle — the seam ADR-0015 left ready (`address`, `width`
   carried; the class becomes a parameter).
2. **Overlay is Memory-owned state** with an explicit clear operation
   (future caller: CIA emulation; test caller: suites), asserted by
   machine reset AND by the RESET instruction (a one-handler CPU edit).
3. ROM is storage with a **load API** and no bundled contents
   (Kickstart images are Francesco's assets; tests use synthetic
   images; bench posture unchanged).
4. The historical reset becomes real: with overlay up and a ROM loaded,
   the CPU's vector fetches at $0/$4 return the ROM's own first two
   longwords — F-M2's ID/JMP/entry layout — through the same timed path
   R0352 built.
5. Blast radius to disclose early: suites that assert the interim
   store's 1 KB bound (arguments-validation tests) need disclosed
   revisions; addresses ≥ $400 become valid chip RAM.
