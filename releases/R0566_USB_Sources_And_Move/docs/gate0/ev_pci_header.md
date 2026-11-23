EV_PCI_HEADER - a public source for the PCI configuration header (R0566 Gate 0)
==============================================================================

What was owed: "a public source for the PCI configuration header sought"
(Roadmap v2.3 section 9B). Today the header layout reaches the record only
through Linux, U-Boot and Circle (research F2.1, sources.md S-PCISIG), which on
PCIe are one lineage and count as one witness (F2.4). His Q3 3d made the
header "a hypothesis confirmed on the board". Nothing here changes that
ruling; it adds witnesses.

SEARCH (A-i). Web searches, 2026-11-22: the PCI Local Bus and PCI Express Base
specifications are distributed by PCI-SIG to members; no public copy on
pcisig.com was found (the xHCI specification itself sends the reader there,
below). Public documents that lay out the standard header for a device they
describe were sought among vendor datasheets. Candidates seen: Intel processor
and PCH datasheets, Volume 2 (several generations; search hits on intel.com,
cdrdv2-public.intel.com, mouser.com, and copies on scribd, wikichip, issuu).
Only an Intel-hosted copy is taken (provenance: the publisher's own server);
third-party copies are not admitted (as the unofficial VL805 datasheet copy,
research S-VL805).

-------------------------------------------------------------------------------
W1. xHCI 1.2c section 5.2 (ALREADY ADMITTED PRIMARY, his Q3 3a)
-------------------------------------------------------------------------------
Intel 868295 rev 1.2c, p.339-342.
- 5.2: "xHCs designed for operation in PCI-based systems shall implement a PCI
  Configuration Space that conforms to either the PCI Specification or the
  PCIe Specification ... The implementer should refer to the appropriate
  specification as published by the PCI Special Interest Group (SIG)".
- 5.2.1: "PCI-based xHCs are required to implement a PCI, Type 0 PCI device
  header as depicted below. xHCs are also required to implement at least the
  first two Base Address Registers (BAR 0 and BAR 1) to enable 64-bit
  addressing. These Base Address Registers are used to point to the start of
  the host controller's memory-mapped Input/Output (MMIO) register space."
- Figure 5-1, "PCI Type 00h Configuration Space Header" (p.340): Device ID |
  Vendor ID at 00h; Status | Command at 04h; Class Code | Revision ID at 08h;
  BIST | Header Type | Master Latency Timer | Cache Line Size at 0Ch; BAR 0 at
  10h; BAR 1 at 14h; Subsystem ID | System Vendor ID at 2Ch; Capabilities
  Pointer at 34h; Max_Lat | Min_Gnt | Interrupt Pin | Interrupt Line at 3Ch;
  FLADJ | SBRN at 60h; 40h-5Ch and 64h-FCh reserved for device-specific and
  PCI capability registers. (The figure is drawn as text boxes; its labels
  are in the text layer, read with the offsets column; protocol A-iv.)
- 5.2.2: Class Code at 09-0Bh, default 0C0330h (PI 30h "USB3 Host Controller
  that conforms to this specification", SCC 03h, BASEC 0Ch).
- 5.2.3: SBRN at 60h; 5.2.4: FLADJ at 61h, default 20h.
Covers: the VL805's own (Type 0) header: where its IDs, its Command register
and its 64-bit BAR are. Consistent with the research's P2 items (IDs 1106:3483
at 00h/02h) [the IDs themselves are HYP, F1.2]. The VL805's word at 50h (its
firmware version, F1.2) lies in "Reserved for Device-Specific" space: the
specification is consistent with a vendor register there and says nothing of
its content.
Does not cover: the Command register's bit meanings; the BAR's encoding and
sizing; the Type 1 (PCI-to-PCI bridge) header the BCM2711's root port
presents (bus numbers, memory window).

-------------------------------------------------------------------------------
W2. Intel 615212-003, 10th Generation Intel Core Processor Datasheet, Vol. 2
-------------------------------------------------------------------------------
sha256 0b4936ca...c345, https://cdrdv2-public.intel.com/615212/615212-003.pdf
(sources_r0566.md item 3b). NOT YET ADMITTED (question D2).
- Table 14-1, "Summary of Bus: 0, Device: 1, Function: 0 (CFG)", the processor's
  PCI Express controller, a PCI-to-PCI bridge (PDF p.336-337): "0h 2 Vendor
  Identification (VID)", "2h 2 Device Identification (DID)", "4h 2 PCI Command
  (PCICMD)", "6h 2 PCI Status (PCISTS)", "8h 1 Revision Identification
  (RID)", "9h 3 Class Code (CC) ... 60400h", "Eh 1 Header Type (HDR) ... 81h",
  "18h 1 Primary Bus Number (PBUSN)", "19h 1 Secondary Bus Number (SBUSN)",
  "1Ah 1 Subordinate Bus Number (SUBUSN)", "20h 2 Memory Base Address
  (MBASE)", "22h 2 Memory Limit Address (MLIMIT)", "24h 2 Prefetchable Memory
  Base Address (PMBASE)", "26h 2 Prefetchable Memory Limit Address
  (PMLIMIT)", "28h 4 ... Upper (PMBASEU)", "2Ch 4 ... Upper (PMLIMITU)", "34h 1
  Capabilities Pointer (CAPPTR)", "3Eh 2 Bridge Control (BCTRL)".
- PCICMD bits (PDF p.340): bit 2 "BME: Bus Master Enable ... 1: This device is
  allowed to issue requests to its primary bus"; bit 1 "MAE: Memory Access
  Enable ... 1: Enable the Memory and Pre-fetchable memory address ranges
  defined in the MBASE, MLIMIT, PMBASE, and PMLIMIT registers"; bit 0 "IOAE:
  IO Access Enable".
- A 64-bit memory BAR (the processor graphics' GTTMMADR, PDF p.96): bits 2:1
  "MEMTYP: 00: To indicate 32 bit base address ... 10: To indicate 64 bit base
  address"; bit 3 "PREFMEM"; bit 0 "MIOS: Hardwired to 0 to indicate memory
  space"; low address bits "Hardwired to 0s to indicate at least 16MB address
  range" (the sizing convention: read-only zero bits define the size).
Reliability (written, as the protocol asks): it is the vendor's description of
its own devices' implementation of the standard header, not the standard; its
authority on a field's OFFSET and bit POSITION is good where the field is a
standard one (VID, DID, PCICMD, Class Code, Header Type, bus numbers, memory
base/limit, BAR type bits), because those must match the PCI specification for
any OS to enumerate the device; it has no authority on Intel-specific fields or
on behaviour of the BCM2711 or the VL805. It is independent of the
Linux/U-Boot/Circle lineage (a different author, a different device).
Failure modes: an Intel-specific deviation mistaken for the standard (guard:
only fields that W1 or the lineage also name are taken); a field present in
one header type and not the other (guard: Type 0 from W1, Type 1 from W2).

-------------------------------------------------------------------------------
WEIGHING (Family B)
-------------------------------------------------------------------------------
- Type 0 layout (the VL805): W1, primary, admitted. With the lineage (HYP) it
  is two independent witnesses. B-i satisfied for the offsets.
- Command bits, BAR encoding, Type 1 layout (the root port): W2 (vendor, not
  admitted) and the lineage (HYP, one witness). If he admits W2 (D2 a), these
  rest on two independent non-primary witnesses; if not, on one. Either way
  his Q3 3d stands: confirmed on the board before built on (P2 reads the root
  port's header and the VL805's IDs as its first readings, research U2, U10).
- No count is used as a resolution (B-iii): W1 and W2 do not vote on each
  other's fields; each is cited only for the fields it covers.
- What remains unobtained: the PCI-SIG texts themselves (and with them the
  "100 ms after PERST#" rule, which reaches the record only through Linux's
  citation of the PCIe CEM specification, F1.2 [HYP]). Stated, not assumed
  absent from the world: "not found publicly in this search".
