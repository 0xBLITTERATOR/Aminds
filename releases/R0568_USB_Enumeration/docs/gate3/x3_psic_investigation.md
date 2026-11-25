# R0568 Gate 3: finding X-3 investigated. The Slot Context Speed for LS/FS devices behind the VL805's integrated hub, with USB 2 PSIC = 1

| | |
|---|---|
| Who ran it | Subagent `gate-deep-investigation`, Fable 5.2 (claude-fable-5-2), no fallback, 2026-11-24 |
| Where | Read-only on every repository. Scratch files in `/home/francesco/aminds-build/r0568-psic-invest/` |
| Recorded by | The coordinating session, from the subagent's final message |

## Answer

**No primary source states the Slot Context Speed value for a low-speed or full-speed device behind a high-speed hub when the USB 2 capability has PSIC = 1 and defines only PSIV 3.**

- xHCI 1.2c leaves the case unspecified.
- Revision 1.2 removed the literal values 1 and 2 that revision 1.1 carried in the Slot Context text.
- All three lineage drivers write 1 (FS) and 2 (LS) unconditionally, and never consult the PSI dwords for this. Circle does so on this very controller.

That evidence is hypothesis-grade and consistent. The board must confirm it.

## Sources read

| Source | Location | Identity |
|---|---|---|
| xHCI 1.2c, Intel 868295 | `/home/francesco/aminds-build/ref-notes-usb/web/specs/868295` (ADR-0088 S1) | PDF sha256 `0b063180…35190`; text layer `spectxt/868295.txt`, sha256 `600f7954…423d9` |
| USB 2.0 | `r0566-sources/usb_20.txt`, from `usb_20.pdf` | pin `d39698a3…` |
| Linux `rpi-6.12.y` | held extract `/home/francesco/aminds-build/ref-linux-rpi/`, commit not verified | `xhci-mem.c` sha256 `5e821841…bcf8` |
| Linux v6.12 `adc218676eef` | four files fetched from `https://raw.githubusercontent.com/torvalds/linux/adc218676eef25575469234709c2d87185ca223a/<path>`, listed below | |
| U-Boot `55084065` | `/home/francesco/aminds-build/ref-uboot` | |
| Circle `7a81e1b4` | `/home/francesco/aminds-build/ref-circle` | |

The four Linux v6.12 files fetched:

| File | sha256 |
|---|---|
| `drivers/usb/host/xhci-mem.c` | `0f08d57f08bebc82cdcbae2764255da5bdd152d95d4fedfb37035a74e313364c` |
| `drivers/usb/host/xhci-hub.c` | `7cc388b724285c0bee84fa54691a5c23b21a9b29416398cd4e6338b6ba3e008e` |
| `drivers/usb/host/xhci-port.h` | `a2ccd447b34c2a4111c7e2f9db4d935fe5c6741c0d1f40300667bbf63f4650f5` |
| `drivers/usb/core/hub.c` | `fffdbb0984fdce15e1b82bf93072f59f37a40a89cbf7e201bd78e47997cf26dc` |

No xHCI errata document is held, and none was searched for.

## What the primary sources state

1. **[PRIMARY] xHCI p.84, §4.5.2:** "Speed = Defined by downstream facing port attached to the device." Footnote 67 (p.305) speaks of "the Speed value that a Root Hub or an external hub reports". The field is the device's own speed.
2. **[PRIMARY] xHCI p.408, Table 6-4, Speed (23:20):** "This field indicates the speed of the device. Refer to the PORTSC Port Speed field in Table 5-27 for the definition of the valid values."
3. **[PRIMARY] xHCI p.376, Table 5-27:** "0 Undefined Speed / 1-15 Protocol Speed ID (PSI), refer to section 7.2.1 for the definition of PSIV field in the PSI Dword".
4. **[PRIMARY] xHCI p.481:** "If this field is non-zero, then all speeds supported by the protocol shall be defined using PSI Dwords, that is, no implied Speed ID mappings apply."
5. **[PRIMARY] xHCI p.485, footnote 120:** "The Default Speed ID Values shall be presented in PORTSC Port Speed field only if no PSI Dwords are defined (PSIC = '0')". This concerns what PORTSC presents, not what software writes into a Slot Context.
6. **[PRIMARY] xHCI p.482-483, the note under Table 7-10:** an xHC with an Integrated Hub and only a high-speed BI "may define ... a single PSI Dword (PSIC = 1), where the PSI Dword at offset 0Ch would define PSIV = 3, PLT = 0, PFD = 0, PSIE = 2, and PSIM = 480." It gives no ID for the LS/FS devices behind that hub.
7. **[PRIMARY] xHCI p.411, §6.2.2.1:** the Input Slot Context is valid if "the Speed field identifies the speed of the device ... if the device is LS/FS and connected through a HS hub, then the Parent Hub Slot ID field references ... the HS hub, the MTT field ..., the Parent Port Number field ...". The xHC must recognise LS/FS from the Speed field, but the encoding is not given.
8. **[PRIMARY] xHCI p.184:** "Software shall not program CErr to a value of '0' when the Slot Context Speed field indicates a Full- or Low-speed device."
9. **[PRIMARY] xHCI p.85, §4.5.2:** "If the device Speed = High-Speed ('3')". This is the only literal Speed value left in the normative body, and it is for HS only.
10. **[PRIMARY] xHCI p.597, Appendix I.4.8 (changes in 1.2; p.596: "removed text is marked with strikethrough"):** the old MTT text read "High-speed hub (Speed = '3' and Hub = '1')" and "Low-/Full-speed device (Speed = '1' or '2', and Hub = '0')", both with thin rules through them (pdfminer: rectangles at y 533, 523 and 512). Table 6-4 on p.408 no longer carries them.
    - **[INF]** Revision 1.2 removed the fixed 1/2/3 from the Slot Context text and put nothing in their place for a hub-attached device. The strikethrough was read from the PDF's geometry, not from a rendered page.
11. **[PRIMARY] xHCI p.304-305, §4.19.9:** Speed behind a hub is addressed for SuperSpeedPlus only.
12. **[PRIMARY] xHCI p.81 (§4.3.7) and p.85:** for an LS/FS device behind a HS hub, software provides MTT, Parent Hub Slot ID and Parent Port Number, "derived from the 'parent' High-speed hub whose downstream facing port isolates the High-speed signaling environment". Route String is set "for all USB devices, irrespective of their speed" (p.408). None of these depends on PSI.
13. **[PRIMARY] USB 2.0 §11.24.2.7.1, Table 11-21 (text-layer page 455):**
    - bit 9: "Low-Speed Device Attached: (PORT_LOW_SPEED) ... 1 = Low-speed device attached";
    - bit 10: "High-speed Device Attached: (PORT_HIGH_SPEED) ... 0 = Full-speed device attached ... 1 = High-speed device attached".

    The hub supplies the speed class (LS, FS or HS), not an xHCI Speed ID.

**Is the Speed of a hub-attached device a PSIV of the root port's protocol?** **[INF]**
- By items 2 and 3, the only defined value space is the PSIVs of §7.2.
- The spec never says which capability's PSIs govern a device that is not on a root port.
- With PSIC = 1, the USB 2 capability defines no LS or FS PSIV, and by item 4 the defaults are not implied.

The spec is silent here, and items 6 and 10 show that the silence falls exactly on this case.

**Where the PSI dword sits.** The spec is inconsistent:
- p.481 says the PSI dwords "immediately follow the Dword at offset 10h";
- Table 7-10's title says "Offset 10h to (PSIC*4)+10h";
- the note on p.483 says "at offset 0Ch".

R0567's L14 shows `d3` (0Ch) = 0 with slot type 0, so on this board the PSI dword is not at 0Ch **[OBS]**. Linux reads the dwords from 10h onward.

## What the lineage does (hypothesis grade; by ADR-0088's independence rule these are not independent witnesses)

- **[HYP] Linux v6.12:**
  - The slot speed is written from `udev->speed` alone: `SLOT_SPEED_HS`, `SLOT_SPEED_FS` or `SLOT_SPEED_LS` (`xhci-mem.c:1096-1106`), fixed at 3, 1 and 2 (`xhci-port.h:43-45`, `58-60`).
  - Behind a hub, `udev->speed` comes from the hub's port status bits (`core/hub.c:2994-2999`).
  - The PSI dwords are read and logged (`xhci-mem.c:2043-2074`, from 10h onward), and used only in the USB 3 BOS and sublink code (`xhci-hub.c:72-211`).
- **[HYP] Linux `rpi-6.12.y`:** identical code (`xhci-mem.c:1085-1104`; PSI read at `2074-2105`).
- **[HYP] U-Boot:**
  - It uses the same fixed values (`drivers/usb/host/xhci-mem.c:795-806`; `include/usb/xhci.h:286-298`).
  - No PSI or PSIC read was found under `drivers/usb/host` or `include/usb`.
- **[HYP] Circle, RASPPI 4:**
  - `Slot.Speed = XHCI_USB_SPEED_TO_PSI (GetSpeed ())` (`lib/usb/xhciusbdevice.cpp:228`).
  - The macros FULL 1, LOW 2, HIGH 3, SUPER 4 (`include/circle/usb/xhciconfig.h:95-104`) sit outside every `#if RASPPI` branch. The conditional at `:88-92` selects only the USB 2 port number.
  - Behind a hub, the speed comes from the port status bits (`lib/usb/usbstandardhub.cpp:360-378`).
  - No read of the Supported Protocol capability was found (grep level).
  - The comment at `xhciconfig.h:78` reads: "USB2: Port 1, HSO=1, IHI=1, HLC=0, PSIC=1 (PSIV=3, PSIE=2, PLT=0, PFD=0, PSIM=480)". It matches L14 and item 6. It is a comment, and the board's dword itself is still unobserved.

## What it implies for the three options

- **(a), recommended, in this form:**
  - W5 reads and logs the USB 2 capability's PSI dwords (PSIC of them, from 10h).
  - W5 requires the root port's PSIV to be defined by a symmetric 480 Mb/s dword; otherwise DEAD "psic".
  - HS = that PSIV.
  - FS = 1 and LS = 2 behind the hub, as a declared **[CONV]**. The ADR says in words that xHCI 1.2c does not define these values when PSIC is non-zero, and that the convention rests on the lineage only.
  - S2 is the confirmation. A failed Address Device on an LS/FS slot is the refutation signature, named in advance.
  - The Parent Hub Slot ID, Parent Port Number, MTT and Route String are unaffected.
- **(b):** the same values cannot be cited to Table 7-13 while PSIC = 1 (item 4). The honest basis is (a)'s convention. Dropping the check without logging loses the one observation still missing.
- **(c), not needed:** by the spec's own note, the PSI dword defines only PSIV 3, so it cannot answer the open question. S2 logs it under (a).
