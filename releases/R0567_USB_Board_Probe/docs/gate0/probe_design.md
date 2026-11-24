R0567 GATE 0 - THE PROBE: WHAT IT DOES, WHAT IT PRINTS, WHAT IT PROVES
======================================================================

Date 2026-11-23. A Gate 0 design for Gate 1 to specify and Gate 2 to review;
nothing here is code. Citations as in docs/gate0_research.md (section numbers
"R1.1".."R1.5" below refer to it); E-numbers to docs/gate0/ev_extracts.txt.

Design rule, from his standing rule ("dobbiamo ridurre al minimo e all'essenziale
i run sulla board"): ONE boot must answer every question the host cannot. So the
probe goes as far as the hardware lets it in one run, prints every value it reads
(not only a verdict), times every wait, and keeps going after a refuted hypothesis
whenever that is safe, so that a surprise costs a corrective release's design, not
a second sitting just to see the next register.


1. THE IMAGE AND THE OPTION
---------------------------

- Option AMINDS_USB_PROBE (macro AM_USB_PROBE), default OFF. Needs AMINDS_SMP (core
  0's named fault path, R1.5) and AMINDS_KICKSTART_ROM (the machine runs after the
  probe). Refused with AMINDS_BOARD_HASH (the hash image must not be perturbed),
  AMINDS_FLIP_CAL, AMINDS_CORES_K, AMINDS_CORE0_PROBE, AMINDS_SUBSTRATE_PROBE (one
  research instrument per image), each refusal a FATAL_ERROR naming the fix, as
  R0562's refusals do (src/hal/rpi4/CMakeLists.txt:771-784).
- With the option OFF, every image is byte-identical to the same image without
  R0567 (kernel8.img and ELF, cmp), for the F (shipped), H (board-hash) and
  bootstrap configurations: R0566's differential tool
  (releases/R0566_USB_Sources_And_Move/tests/host/build_identity_r0566.sh) is reused.
- The probe image (S1's): the shipped configuration (flip core, cut, cores, disk
  menu on, Workbench 1.3's ADF in the drive) plus -DAMINDS_USB_PROBE=ON. After the
  probe returns, kernel_main continues exactly as in the shipped image: the guest's
  input is the RP2040 over UART0, as always.


2. WHERE AND ON WHICH CORE
--------------------------

- Core 0, at initialisation: one call in kernel_main after smp_rpi4_release_all()
  (main.c:3577) and before marker 5 (main.c:3597), under #ifdef AM_USB_PROBE.
  At that point: the MMU and caches are on with the probe's two extra descriptors
  (built before mmu_enable); core 0's vectors are installed (:3549); the UART is
  up; the property mailbox is core 0's (core 2 waits for ctl.start, which comes
  only in fc_start, main.c:2404); no audio DMA runs yet; no machine stage has
  started.
- Not core 3: core 3 stays in its wfe loop at P2. Its worker, its rule set and the
  ADR-0079 D1.3 / ADR-0084 row 1 amendments are P3's (Roadmap v2.3 §9B Core 3,
  P3's row). Core 3 has no console and no named fault path (R-SMP-ASYNC), and the
  notify must be core 0's before the handover (R1.2).
- Duration: about 0.2 s on success (100 ms after PERST#, the link, the firmware
  load, a few ms of commands), at most about 6 s on a failure path (every wait is
  bounded, §6), then the boot continues.


3. THE SEQUENCE (the variant chosen at each point the lineage differs)
----------------------------------------------------------------------

Every step prints a marker "[USBP] > <step>" and flushes the UART (uart0_tx_flush)
BEFORE its first risky access, and a result line after it. RC = the root complex
registers at 0xFD50_0000; CFG1 = bus 1 device 0 config space through
EXT_CFG_INDEX/DATA; XB = the xHC's BAR0 in the CPU view, 0x6_0000_0000; all accesses
32-bit (R1.4).

 P0  board facts through the mailbox: get firmware revision (0x00000001, existing
     am_fb_rpi4_query_firmware_revision) and get board revision (0x00010002, through
     the one new probe-only call of am_fb_rpi4.c that P9 also uses). No PCIe access
     yet.
 P1  RC read-only snapshot (U10): REVISION 0x406C, STATUS 0x4068, SW_INIT_1 0x9210,
     HARD_DEBUG 0x4204, MISC_CTRL 0x4008, the RC's header dwords 00h and 08h.
     Then ISR_EL1 checkpoint.
 P2  reset: SW_INIT_1 bits 1 and 0 set (bridge reset, PERST#); wait 200 us;
     bit 1 cleared; HARD_DEBUG bit 27 (SERDES_IDDQ) cleared; wait 200 us.
     (200 us: the top of Linux's usleep_range(100, 200), above U-Boot's 100.)
 P3  configure (all in the RC's own block, no link needed): MISC_CTRL |=
     SCB_ACCESS_EN | CFG_READ_UR_MODE | RCB_MPS_MODE | RCB_64B_MODE, MAX_BURST = 0,
     SCB0_SIZE = 15 (1 GB); RC_BAR1 size 0; RC_BAR2 = offset 0, size 15 (1 GB);
     RC_BAR3 size 0; PRIV1_LINK_CAPABILITY ASPM bits = 0 (U-Boot's choice: no power
     management on a polled bare-metal link); PRIV1_ID_VAL3 class = 0x060400;
     outbound window 0: WIN0_LO = 0xF800_0000, WIN0_HI = 0, BASE_LIMIT = 0x03F0_0000
     (base MB 0x6000 & 0xFFF = 0 in 15:4, limit MB 0x603F & 0xFFF = 0x03F in 31:20),
     BASE_HI = 0x6, LIMIT_HI = 0x6 (64 MB: CPU 0x6_0000_0000..0x6_03FF_FFFF ->
     PCIe 0xF800_0000..0xFBFF_FFFF, the DT's window, bcm2711.dtsi:577-578);
     VENDOR_SPECIFIC_REG1 bits 3:2 = 0. Every register read back and printed.
     RC mode checked: STATUS bit 7 must be 1, else FAIL "endpoint".
     Chosen against Linux: Linux's L1/L0s advertisement and its CLKREQ/L1SS "default"
     mode are not used (the link's power states are irrelevant to a polled probe and
     each is one more unconfirmed write); HARD_DEBUG's CLKREQ bits are left clear
     ("safe" in Linux's own terms, :1259-1264). MSI/INTR2 masking (U-Boot :698-702)
     is not done: nothing is routed to the ARM (no GIC, DAIF masked).
     The windows are written before PERST# is released (Linux's order); the bridge
     header after link-up (Circle's).
 P4  link: SW_INIT_1 bit 0 cleared (PERST# released); wait 100 ms; poll STATUS
     every 1 ms until DL_ACTIVE (0x20) and PHYLINKUP (0x10) are both set, at most
     1,000 ms more (the lineage stops at 100 ms; the probe keeps looking and prints
     WHEN, so a slow link is a finding, not a FAIL, up to 1.1 s). FAIL "link down"
     after that. Then ISR_EL1 checkpoint.
 P5  spread spectrum (non-fatal): the MDIO sequence of R1.1 S10, the SSC and PLL
     bits printed; a timeout in the MDIO handshake (100 us each, as the lineage)
     is printed and the probe goes on.
 P6  link status: the RC's PCIe capability Link Status half-word (in the dword at
     0xAC + 0x10, bits 31:16): current speed and width printed.
 P7  the bridge header (bus 0, Type 1): bus numbers 0/1/1 (dword 18h), memory base
     0xF800 and limit 0xFBF0 (dword 20h), Command |= memory space | bus master (bits
     1 and 2 of 04h). Read back and printed with the header type byte (0Eh) and
     class (08h).
 P8  VL805 config (pre-notify): CFG1 dword 00h, read every 1 ms while it reads
     0xFFFF_FFFF (CFG_READ_UR_MODE's "unsupported request" answer [HYP]) for at most
     1,000 ms; FAIL "no device" after that. Then dwords 08h, 0Ch, 10h, 14h, 50h, 60h.
     ISR_EL1 checkpoint.
 P9  the notify, form A: tag 0x00030058, value buffer 4, request word 0, value
     0x0010_0000; printed: the overall response code, the tag's third word (bit 31 =
     recognised, the wiki's rule), the value back, the round-trip time; wait 1 ms
     (above Linux's 200-1000 us and U-Boot's 200 us). Then STATUS (link still up?),
     CFG1 00h and 50h again (did the firmware change?), ISR_EL1.
     Decision (all printed): if the overall code is not 0x8000_0000 or bit 31 of the
     tag word is clear -> form B NOW, without touching XB (a controller without its
     firmware is never read: U2's "is reading its memory BAR then safe" is not
     tested).
 P10 BAR0: sizing (write 0xFFFF_FFFF to 10h, read, restore), size printed; refused
     if larger than 64 MB. BAR0 = 0xF800_0000, BAR1 = 0; Command |= memory space |
     bus master. Read back.
 P11 the controller alive: XB dword 00h (CAPLENGTH, HCIVERSION); then USBSTS at
     XB + CAPLENGTH + 04h polled every 1 ms until CNR (bit 11) is 0, at most 2,000 ms.
     "Silent" = HCIVERSION reads 0x0000 or 0xFFFF, or CNR never clears.
     If silent after form A and form B has not been tried: the notify, form B
     (request word 4, otherwise identical), 1 ms, then P11 again once.
     If silent after form B: FAIL "controller silent".
 P12 capability dump: HCSPARAMS1/2/3, HCCPARAMS1, DBOFF, RTSOFF, HCCPARAMS2 (raw);
     decoded fields printed with their expectations (R1.4). Refusals before any
     write: PAGESIZE without bit 0 (4 KiB) -> FAIL; scratchpad count > the reserve
     (32 pages) -> FAIL "scratchpad"; MaxSlots = 0 -> FAIL.
 P13 operational dump: USBCMD, USBSTS, PAGESIZE, CRCR (low dword; CRR), DCBAAP,
     CONFIG.
 P14 extended capabilities: walk from xECP, at most 32 entries, never past BAR0's
     size; for each, ID and offset; for Supported Protocol (ID 2) the revision, name
     string, port offset and count, protocol-defined bits, PSIC, slot type; for USB
     Legacy Support (ID 1) the raw dword (BIOS/OS semaphores) - printed, no handoff
     written (nothing on this board is a BIOS; a set "BIOS owned" bit is a finding).
 P15 ports before Run: PORTSC 1..MaxPorts raw, decoded CCS, PED, PP, PLS, speed.
 P16 controller reset: HCH must be 1 (else R/S = 0 and wait for HCH, at most 100 ms);
     USBCMD.HCRST = 1; poll until HCRST = 0 and CNR = 0, at most 1,000 ms (xHCI
     p.360: no Operational or Runtime write while HCRST is 1).
 P17 the structures (memory of §4): zero, write, clean (dc cvac, dsb sy):
     DCBAA[0] = scratchpad array (if the count > 0), DCBAA[1] = 0; the array's
     entries = the scratchpad pages; command ring 16 TRBs, TRB 15 a Link TRB to TRB 0
     with Toggle Cycle = 1 and cycle 0; event ring 64 TRBs; ERST[0] = {event ring,
     64}. Program: CONFIG.MaxSlotsEn = 1; DCBAAP (low dword, then high); CRCR =
     ring | RCS 1 (low, then high); interrupter 0: IMAN = 0 (IE 0), ERSTSZ = 1, ERDP
     = event ring base, ERSTBA = ERST (written last, xHCI p.70); USBCMD.INTE stays 0.
     Physical addresses printed.
 P18 Run: USBCMD.R/S = 1; poll HCH = 0, at most 100 ms. ISR_EL1 checkpoint.
 P19 No Op: TRB 0 = No Op Command (type 23, cycle 1), clean, dsb sy, doorbell 0 =
     0. Poll the event ring at its dequeue index (dc civac, dsb sy, read the 16
     bytes) every 10 us, at most 100 ms; every valid event is printed (type,
     completion code, slot, pointer, port for type 34); a Command Completion Event
     ends the wait; ERDP written with the address of the first not-yet-valid TRB and
     EHB = 1 after each batch (xHCI p.162-164).
 P20 Enable Slot: TRB 1 = Enable Slot (type 9, Slot Type = the USB 2 Supported
     Protocol's Protocol Slot Type, cycle 1); the same doorbell and poll.
 P21 ports after Run: wait 100 ms (polling the event ring meanwhile for Port Status
     Change Events, printed), then PORTSC 1..MaxPorts as P15.
 P22 stop: USBCMD.R/S = 0; poll HCH = 1, at most 100 ms (xHCI: within 16 ms); final
     USBSTS. The controller is left halted, its memory never reused; PERST# is not
     re-asserted (a halted xHC issues nothing).
 P23 RESULT line; the probe returns; the boot continues.


4. THE CONTROLLER'S MEMORY (design (a), his D1; under (b) only §4's mechanism changes)
--------------------------------------------------------------------------------------

One static array in usb_probe.c's .bss, aligned to 64 KiB, 37 pages of 4 KiB
(148 KiB): page 0 DCBAA (2 entries used), page 1 scratchpad array, page 2 ERST,
page 3 command ring (16 TRBs; the rest of the page zero, against TRB_OVERFETCH),
page 4 event ring (64 TRBs), pages 5-36 the scratchpad buffers (reserve 32).
Every structure alone in its page: no PAGESIZE or 64 KB boundary is crossed
(xHCI Table 6-1, p.403-404) and no cache line is shared. Hand-over rules: CPU
writes a structure -> dc cvac over its lines -> dsb sy -> the MMIO write that
hands it over; CPU reads a line the controller writes -> dc civac -> dsb sy -> the
load (the secondaries' read protocol, smp_rpi4.c:16-18). The scratchpad pages are
zeroed and cleaned once and never touched again by the CPU. Addresses written to
the controller = CPU physical addresses (identity inbound window, 1 GB).


5. THE LINES, AND WHAT EACH MEANS (decided in advance)
-----------------------------------------------------

Legend: PASS = the line shows what the step must show for the probe to continue;
FAIL = the probe stops there (RESULT FAIL step=n); HYP = a hypothesis the line
confirms ("hyp=ok") or refutes ("hyp=REFUTED"); a refuted hypothesis is a finding
for P3's design, not a FAIL, unless marked.

 L0  [USBP] start R0567 option=AMINDS_USB_PROBE
       PASS if printed: the probe image is the one booted.
 L1  [USBP] fw rev=0x........ board rev=0x........
       HYP board rev decodes (revision-codes.adoc bit layout) to type 0x11 (4B),
       memory 1GB, revision 5. A different revision is a finding (the EEPROM rule
       R1.2 depends on it), not a FAIL.
 L2  [USBP] rc pre: rev= status= swinit= hdbg= miscctl= id= class=
       U10 retired by the reading itself. Meaning of status's bits 5:4: both set =
       the bootloader left the link up; clear = it did not. No PASS/FAIL. A hang
       here (no L2 after its marker) = the RC block is not accessible (clock or
       power) [FAIL F1].
 L3  [USBP] rc reset ok swinit= hdbg=
       PASS: swinit bit 1 = 0 and bit 0 = 1 (PERST# still asserted), hdbg bit 27 = 0.
       HYP refuted if a bit does not read as written.
 L4  [USBP] rc cfg miscctl= bar1= bar2=lo/hi bar3= linkcap= idval3= win0=lo/hi bl=
     bh= lh= endian= mode=rc
       PASS: every readback equals the value written (S1-S8 of R1.1 confirmed);
       mode=rc (STATUS bit 7). FAIL "endpoint" if bit 7 = 0. A readback that differs
       = that register fact REFUTED (named on the line); the probe continues.
 L5  [USBP] link up t_us=<from PERST# release> status=0x...
       PASS: up, status & 0xB0 = 0xB0. HYP "up within 200 ms" (the lineage) ok or
       REFUTED (up later). FAIL "link down" after 1.1 s.
 L6  [USBP] ssc ssc=<0|1> pll=<0|1> lnksta=0x.... speed=<1|2> width=<n>
       HYP speed 2 (5 GT/s) width 1 [INF: VIA's product page, PCIe 2.0 x1]; ssc=1
       pll=1 [HYP]. Never a FAIL.
 L7  [USBP] bridge hdr=0x01 class=0x060400.. bus=00/01/01 mem=F800/FBF0 cmd=0x....
       PASS: readbacks as written; header type 01h (Type 1) and class 060400h
       confirm ADR-0088 S4's Type 1 layout on this board (its register row
       "the PCI header layout on the board" closed for the root port).
 L8  [USBP] vl805 pre id=0x........ t_us= class=0x........ hdr=0x.. bar0= bar1=
     w50=0x........ w60=0x........
       PASS: id read (not all-ones) within 1 s. HYP id = 0x34831106 (VIA VL805);
       class bits 31:8 = 0x0C0330 (xHCI §5.2.2, an xHC "shall"); hdr 00h; these close
       ADR-0088 S4's row for the Type 0 header. w50 before the notify: recorded, no
       expectation. FAIL "no device" if all-ones after 1 s.
 L9  [USBP] notify A len=0 code=0x80000000 tag=0x8000.... val=0x00100000 rt_us=
     then status=0x... w50=0x........ isr_a=<0|1>
       PASS: code 0x80000000 and tag bit 31 set (the firmware recognised the tag).
       HYP tag recognised: REFUTED if bit 31 clear -> form B follows at once (L10).
       w50 after: HYP >= 0x0138C0 (the split-transaction fix's version; below it,
       VLI_HUB_TT_QUIRK applies at P3). status: link must still be up (the
       VideoCore's load did not reset the link) - if down, FAIL "link lost".
 L10 [USBP] notify B len=4 ...      (printed only if needed)
       Its appearance alone says form A was not enough: request-length dissent
       (F2.4) settled for this firmware: "B needed". If L10 never appears and L11
       passes, the dissent is settled "A suffices" for this firmware.
 L11 [USBP] bar0 size=<bytes> bar0=0x........ cmd=0x.... | xhci caplen=0x.. hciver=0x....
     cnr_clear_us=<t> form=<A|B>
       PASS: hciver not 0x0000/0xFFFF and CNR cleared within 2 s (U2 retired: the
       firmware loaded and the controller answers). HYP hciver = 0x0100 (ADR-0088's
       row "HCIVERSION = 0x100 on the board's VL805": closed either way, its value
       recorded). FAIL "controller silent" after both forms.
 L12 [USBP] caps slots= intrs= ports= ist= erstmax= spb= spr= ac64= csz= ppc= xecp=
     dboff= rtsoff= hcc2=
       HYP ports=5, slots>=32, csz=0, spb>0 (Circle). FAIL only for pagesize, a
       scratchpad count above 32, or slots=0 (P12).
 L13 [USBP] op usbcmd= usbsts= pagesize= crcr= dcbaap= config=
       PASS: pagesize bit 0; usbsts HCH=1, HSE=0, HCE=0.
 L14 [USBP] xcap id=<n> off=0x... [proto "USB " <maj>.<min> ports <o>-<o+c-1>
     hso= ihi= hlc= blc= psic= slottype=] (one line per capability)
       HYP: USB 2.0 ports 1-1 ihi=1 hso=1 hlc=0 psic=1; USB 3.x ports 2-5 psic=1;
       slottype=0. ihi=1 confirms the internal hub (F1.5) through the controller's
       own register (xHCI §4.24.2.1's rule), the first hardware confirmation of the
       fact P3 is built around.
 L15 [USBP] ports pre p1=0x........ ... p5=0x........ (decoded ccs/ped/pp/pls/spd)
       Recorded; no expectation before Run.
 L16 [USBP] hcrst done t_us= usbsts=
       PASS within 1 s; FAIL "reset" otherwise.
 L17 [USBP] mem dcbaa=0x... sparr=0x... sp=<n> cr=0x... er=0x... erst=0x...
       Recorded (the physical addresses the controller was given).
 L18 [USBP] run hch=0 t_us= isr_a=
       PASS within 100 ms; FAIL "run" otherwise.
 L19 [USBP] ev type=34 port=<n> code=<c>   (zero or more lines, any time after L18)
       Recorded: which root ports report a connection when the controller starts.
       HYP: port 1 (the internal hub) [INF].
 L20 [USBP] noop cce code=1 slot=0 ptr=<cr+0> t_us=
       PASS: the first DMA round trip in both directions (the controller read our
       command ring and wrote our event ring) and polling works: U1's first half
       retired; the inbound window (1 GB at 0) and design (a)'s maintenance
       CONFIRMED. FAIL "noop timeout" (no event in 100 ms) or "noop code=<c>".
 L21 [USBP] enslot cce code=1 slot=<s> ptr=<cr+16> t_us=
       PASS: code 1 and slot in 1..1: the "hang at the first Enable Slot" (U1)
       retired; the DCBAA and the scratchpad reached the controller. code 9 (No
       Slots) or another code = FAIL with the code printed.
 L22 [USBP] ports post p1=0x........ ... p5=0x........ (decoded)
       HYP p1 ccs=1 speed=3 (high speed: the internal hub) [INF]; p2-p5 ccs=0
       (nothing in the sockets). A connected p1 confirms F1.5 from the port side.
 L23 [USBP] stop hch=1 t_us= usbsts=
       PASS within 100 ms (spec 16 ms).
 L24 [USBP] RESULT PASS | RESULT FAIL step=<n> reason=<...>   then "[USBP] end"
       The release's board verdict. PASS = L5, L8, L11, L20, L21 all PASS.
 L25 isr_a=<0|1> on L2, L5, L8, L9, L18, L24 (ISR_EL1 bit 8)
       PASS: 0 everywhere. A 1 = an asynchronous abort pending since the previous
       checkpoint, which localises it; the RESULT line is then FAIL even if every
       step passed ("serror after step n").
 After L24: the usual boot lines and the Kickstart stage. Workbench 1.3 at the
 desktop with the RP2040's mouse moving the pointer = the probe did not disturb the
 machine (U8 on the board).


6. FAILURE REPORTING (R1.5 applied)
-----------------------------------

 hang        last line is a "[USBP] >" marker; the marker names the access.
 sync abort  "[SMP] FATAL core 0 el=1 vec=... esr=... far=..." after a marker; far
             is the address touched. The board halts (no Workbench).
 async abort isr_a=1 at the next checkpoint; RESULT FAIL.
 timeout     "[USBP] FAIL <step> <reason> t_us=<waited>"; the probe returns; the
             boot continues to Workbench.
 bounds      link 1.1 s; device ID 1 s; CNR 2 s per form; HCRST 1 s; Run, each
             command, stop 100 ms each; MDIO 100 us per transaction. The notify's
             reply wait is the existing mbox_call's (unbounded): a VideoCore that
             never answers shows as a hang at the "notify" marker.


7. WHAT THE HOST DECIDES BEFORE THE SITTING (Gate 3/4; no board needed)
-----------------------------------------------------------------------

 H1 default images byte-identical with the option OFF (F, H, bootstrap; cmp).
 H2 the probe image builds; each refusal fires (CMake), with its message.
 H3 the encoders, against values derived by hand in the spec: the outbound window
    registers (0xF8000000 / 0 / 0x03F00000 / 6 / 6), the inbound size encodings
    (15), the config index (0x00100000 for 1:0.0), the notify buffers of forms A and
    B (word by word), the TRBs (No Op, Enable Slot with slot type, Link with TC), the
    ERST entry, the ERDP and CRCR write values, the extended-capability decoders.
 H4 the sequence against a scripted fake controller on the host (the probe unit
    built with its MMIO and mailbox accessors redirected): every branch of §3 and
    §5 - link down, ID all-ones then present, tag ignored -> form B, CNR stuck,
    silent after B, scratchpad over the reserve, events out of order (type 34
    before 33), an event ring wrap, a wrong completion code, a timeout - prints the
    designed line and stops or continues as designed. The board then reads only the
    hardware's answers.
 H5 the tables: build_tables compiled on the host with the option on and off: equal
    except g_level2_top[490] and g_level1[24], each a device_block; g_level1[0] and
    [64] unchanged (R-SMP-MAPCOUPLE's re-check, mechanically).
 H6 structural: no probe symbol in a default image (nm); the notify's only caller
    is the probe, called from kernel_main before fc_start (ADR-0084 D3.5's check,
    tests/check_flip_mbox.sh, amended: M1 ten functions, M2 the probe's caller, a
    new order row); the probe unit makes no interrupt-unmasking instruction (no msr daif*,
    no msr to IMAN/USBCMD with IE/INTE set: the encoders' constants checked);
    check_smp_release.sh R8 with its declared hunk; den/flip worker scans pass on the
    probe image.


8. WHAT THE ONE BOOT RETIRES
----------------------------

 U1  first DMA round trip                L20, L21
 U2  the VL805's firmware and the tag    L8/L9 (w50 before/after, tag bit), L10's
                                         presence or absence, L11
 U3  the mailbox's owner                 L9 before fc_start, and no "WARNING
                                         flip-mbox" later in the boot (the
                                         handover still works)
 U4  no primary source for the RC        L3, L4, L5, L7, L8 readbacks and IDs
 U8  the MMU changes                     H1, H5 on the host; L2-L23 working and
                                         Workbench booting on the board
 U10 the state the firmware leaves       L2
 U11 invisible aborts                    L25 and core 0's FATAL path
 plus ADR-0088's two board rows (HCIVERSION; the header layout) and the facts P3
 needs: MaxPorts, the port map, IHI, the slot type, CSZ, AC64, the scratchpad
 count, the firmware version (VLI_HUB_TT_QUIRK or not), the connected port.
 Not retired here (by design): U5 (the hub and its TT), U6 beyond the ring quirks,
 U7 (the Competition Pro): P3's S2.
