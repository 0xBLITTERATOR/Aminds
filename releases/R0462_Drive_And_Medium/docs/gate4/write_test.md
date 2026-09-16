# R0462 Gate 4, specification §7.3 — the write test, read back independently

**Run 2026-09-16 on the host.** The guest wrote a file at boot; the medium's
bytes were saved and read back with the pinned, independent tool. Nothing
here was measured on hardware.

## Method

1. A **scratch copy** of `Wb13_1.adf` outside the repository (the original is
   read in place, never copied into the tree; the scratch copy's bytes never
   enter a commit).
2. Its `s/startup-sequence` rewritten on the host by
   `tests/host/adf_startup_edit.py` — content only, in the file's existing
   two data blocks, so no block is allocated, freed or moved. The script
   verifies the layout against the image first (stored checksums recomputed,
   `byte_size` compared with the length `unadf` reports).
   *Why not the pinned tool: `unadf` cannot write. Recorded as a deviation
   from ADR-0059 D8's method in the specification (§7.3); the independence
   that matters — the read-back — is unaffected.*
3. The edited image **read back with `unadf` before the run**, so what the
   model receives is known to be a valid filesystem carrying the intended
   script.
4. The model booted from it for 3,000 PAL frames; the medium's 901,120 bytes
   saved to a host file.
5. That file read back with **`unadf` 0.7.11a-7+b2**, `/usr/bin/unadf`,
   **sha256 re-read immediately before each check** and matching the pin
   `e5e67cc984bad42c806d13d8b87336624850fb47bbdd4d149aa0f5c641b3ff5d`.

The script the guest ran (its whole functional part):

```
cd c:
Echo "AMINDS R0462 disk write test"
MakeDir DF0:amindsdir
Echo >DF0:aminds.txt "AMINDS-R0462-WRITE-TEST-OK"
Echo "wrote DF0:aminds.txt"
```

## The first attempt failed, and the reason is recorded rather than patched over

The first run's script ended its line with the redirection —
`Echo "AMINDS-R0462-WRITE-TEST-OK" >DF0:aminds.txt` — and the guest
performed **no disk write at all**: `generation` 0, `last_write_cck` 0, and
no DSKLEN value with bit 14 ever entered
(`write_test_first_attempt_2500.log`).

The diagnosis came from the guest's own memory, not from the screen (the
rendered text cannot be read reliably — see §7.2's finding). Dumping chip RAM
found nothing, because **exec puts DOS and the CLI in slow RAM** — the A501
trapdoor is the largest free block on this machine. Dumping `$C00000`–
`$C7FFFF` found, beside the file name and the script's own text, Echo's
argument template `,NOLINE/S,FIRST/K,LEN/K` and its error string
**`Invalid argument to ECHO`**: the CLI had passed `>DF0:aminds.txt` to Echo
as an argument instead of opening it, so no file was ever created and nothing
was ever written.

**AmigaDOS 1.3 takes the redirection immediately after the command name**,
which the disk's own original startup-sequence does twice (`c:SetPatch >NIL:`,
`FF >NIL: -0`). The corrected script does the same. The instrument keeps the
slow-RAM dump, because that is what made the failure legible.

## The run that wrote — the numbers

From `write_test_3000.log`, frame 3,000:

| figure | value |
|---|---|
| DSKBLK | 46 |
| DSKSYN | 0 |
| head cylinder / side (final) | 40 / 0; highest cylinder reached **72** |
| DSKLEN values entered | `0000` ×1, `4000` ×47, `9CBE` ×38, **`DA9F` ×8** |
| `bad_sectors` | **0** |
| `generation` | **8** |
| `last_write_cck` | 87,332,817 |
| writes-quiet at the end | **1** |

`DA9F` is the write: DMAEN set, **bit 14 (WRITE) set**, length `$1A9F` =
**6,815 words**. Eight such transfers — the two new files' header, data,
directory and bitmap blocks — each decoded back into the medium by the drive,
none of them producing a single bad sector.

## The independent read-back — both outcomes the specification names

**Positive** (`unadf_readback.log`, exit status 0): the volume mounts and
lists, and it carries **two entries that were not on the source image**:

```
         2025/09/08  18:19:30  amindsdir/
     27  2025/09/08  18:19:34  aminds.txt
```

Extracted with `unadf … aminds.txt -d <scratch>`, the file is 27 bytes and
its content is exactly what the guest was told to write:

```
AMINDS-R0462-WRITE-TEST-OK
```

The volume's fill moves 98.0 % → 98.2 %, consistent with two new objects, and
`unadf` reports no listing error.

**Negative** (the case §7.3 defines, exit status **1**): a zero-filled
901,120-byte file is refused —

```
Warning <adfReadRootBlock : id not found>
Can't mount the dump device 'zero.adf'.
```

so a silent pass cannot be mistaken for a valid filesystem.

**A third check, free:** the medium handed back after the 9,000-frame
**read-only** run is **byte-identical** to `Wb13_1.adf` (sha256 `921ccb7e…`)
and mounts and lists identically. Reading a disk changes nothing.

## What this confirms, and the one hypothesis it contradicts

- **C-DM8's counter at 0** — confirmed: 8 real write transfers, decoded, with
  `bad_sectors` 0.
- **G1, G3, G4 hold against a real guest write**: Kickstart's own trackdisk
  wrote MFM that this release's decoder read back into ADF offsets that
  `unadf` — which shares no code with Aminds — then parsed as an Amiga
  filesystem. That is not a discharge (a hardware trigger still governs them,
  ADR-0061's Register), but it is the strongest evidence so far.
- **H-DM1 is contradicted in its second clause, by measurement.** The
  hypothesis reads *"Kickstart 1.3 writes a track as one write transfer, **no
  longer than one revolution**"*. The transfer is **6,815 words** against a
  PAL track of **6,334** — **1.076 revolutions**. Every real write therefore
  **saturates the written run and produces a seam** (D5.1/D5.3), which is the
  path the decoder took eight times here with no bad sector. The first clause
  (one transfer per track) holds. Registered; its trigger — "§7.3 applying
  fewer than 11 sectors" — did not fire, and the figure is now measured
  rather than assumed.
  *(For symmetry: the read transfer is `$1CBE` = 7,358 words = 1.162
  revolutions, so reads over-read by design too.)*
