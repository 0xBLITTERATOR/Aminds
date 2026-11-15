# Eon (The Black Lotus) - research record

Roadmap §6 research, 2026-11-15, Opus 5.5.
- No `src/` change and no board run.
- The ROM and the disk images are read in place and identified by sha256: disk A `274bf446…`, disk B `5eda75cb…`, ROM `ee05862d…`.
- Disk A has a DOS bootblock; disk B is a data disk.
- This file was written into the branch by the orchestrating session from the research agent's report, because the harness refused the agent's own write. The evidence files under `evidence/` and the probe `tools/research/eon_probe.c` are the agent's.

## 1. Disk A runs on the host (`evidence/e1_host_runs.txt`, `e2_probe_disk_a.txt`)

- Kickstart 1.3 boots disk A and the demo plays: 45,000 fields (900 s of machine time) with no error or stop.
- The loader reads cylinders 1-79, both sides, from field 251 to 7,298.
- At field 7,514 it turns the motor off and waits. A floppy icon with a red "2" is in every sampled frame from 7,750 on; frames were sampled every 250 fields.
- Without disk B the demo keeps running, and the picture is noise by about field 20,000.

## 2. How disk B is asked for (`e3_probe_swap.txt`, `e4_poll_test.txt`, `e6_wrong_disk.txt`)

- **The poll:**
  - Every two fields, with the motor off and DF0 selected, the demo reads CIA-A PRA (`$BFE001`) and keeps only bit 2, DSKCHANGE*.
  - The test is `move.b (a5),d0 / andi.b #$04,d0 / bne` at `$C064A4`, in slow RAM.
  - DF1-DF3 are never selected after boot: 0 of 401 port lines.
- **The swap:**
  1. The demo sees the removal (DSKCHANGE* low).
  2. About every 51 fields it steps the head once and reads the line again. This is AHRM Table 8-5: low "until a disk is inserted AND a step pulse is received".
  3. It sees disk B at field 8,102, two fields after the insert.
  4. It seeks to track 0 at one step per two fields, then turns the motor on and waits for RDY*.
  5. It reads all 160 tracks of B (fields 8,254 to 16,070). The "EON" end title appears between fields 16,000 and 16,500, then silence. There is no further request up to field 21,999.
- **Wrong disk (A put back):** the demo reads track 0 on both sides, rejects the disk and returns to polling. The icon stays.
- **Oracle with the swap (`e5_oracle.txt`):** 17,000 fields against the Frozen Reference. Frames PASS, audio 0 differing samples.

## 3. What the machine supports

| Need | Host | Board | Source |
|---|---|---|---|
| Disk change in DF0 | yes: `refexport --script` `disk eject` / `disk insert`; the path may not contain spaces | yes: Ctrl + Left-Amiga + Left-Alt moves to the next `.adf` in directory order; the insert comes 100 fields after the eject, and a second press within that time is refused | ADR-0061 (`am_drive.c`, Table 8-5), R0479, ADR-0071 |
| DF1 | no | no | ADR-0055 D1, "no external drives"; Eon does not need it |
| 512 K chip + 512 K slow RAM at `$C00000` | yes | yes | R0358, ADR-0016; Eon's code runs there (80-95 % of CPU bus cycles) |

No BPU = 7 and no HAM were seen in fields 0-10,499, sampled at instruction boundaries. Disk B's part was not sampled. The poll never tests RDY* with the motor off, so C-DK2 does not apply.

## 4. What is missing

Nothing in the machine.
1. **Sitting procedure, no code:**
   - B must be the next entry after A in the card's directory.
   - The image is built with `-DAMINDS_DISK_IMAGE="Eon (The Black Lotus) A.adf"`.
   - The gesture is pressed once, after the "2" icon appears.
   - Do not swap before the icon. The loader does not watch DSKCHANGE* while it reads A; this is inferred.
2. **Optional:** let `refexport`'s script take paths with spaces. That is in `tools/`, not architecture.
3. **DF1, only if wanted for other titles:** this is architecture and only a proposal. It needs a second drive instance with new state, the identification register (node0111, which reopens C-DK2) and a second disk path on the board. It touches ADR-0055 D1, ADR-0061, ADR-0059, ADR-0071, ADR-0068 A2, and ADR-0023 A1 if the Reference must model it too.

## 5. Established, inferred, unknown

- **Established:** sections 1-3 on the host.
- **Inferred:**
  - the icon appears at about field 7,514;
  - a swap before the icon would not be seen.
- **Unknown:**
  - what a real A500 shows;
  - the board's speed on this title;
  - whether Eon runs with 512 K alone (the machine has no such configuration);
  - whether the board's gesture gives the same result with this title;
  - the pictures were not judged against hardware.
