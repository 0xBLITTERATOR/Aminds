/*
 * am_disk_medium.h - THE DISKETTE (R0462, ADR-0061 D1).
 *
 * One diskette's worth of bytes, in ADF order, plus a change counter.
 * That is the whole type: no geometry, no filesystem, no MFM. The drive
 * (am_drive.h) is what turns these bytes into a track and a written
 * track back into these bytes.
 *
 * THE CALLER OWNS IT, IN STATIC STORAGE (D1.2), and that is a decision
 * rather than a convenience:
 *
 *   - a diskette is NOT the machine's memory. It survives every reset,
 *     it is swapped while the machine runs, and it outlives the machine
 *     that reads it. ADR-0016 B1 rejected "pointers to external buffers"
 *     for am_memory_t's own storage; D1.4 answers B1 for REMOVABLE MEDIA
 *     only, and pays the price it names: a SNAPSHOT IS MACHINE +
 *     MEDIUM, compared as two objects (D7.1(e));
 *   - 880 KiB inside am_machine_t would put 880 KiB into every
 *     cross-instance equality helper in tests/ (eighteen files hold one)
 *     and into the Pi 4 image's static footprint (D1.5);
 *   - the machine NEVER allocates it and NEVER resets `generation`.
 *
 * DETERMINISM IS KEPT BY CONSTRUCTION (§4.4), not by hoping: the machine
 * reads no host time, and `bytes` changes through exactly two writers -
 * the drive's decoder (D5.3), while the medium is inserted, and R0463's
 * pre-insert load, which happens between machine steps. That is the
 * medium's EXCLUSIVE-WRITER RULE (D6), and it is the invariant any
 * second writer would have to re-argue.
 *
 * WHAT R0463 GETS FROM THIS FILE (ADR-0059 D10, items 1 and 4): the
 * storage, and `generation` as the change indicator it compares against
 * its own mark. The mark is R0463's; the machine only advances the
 * counter, and only when a decoded guest write actually changes a byte.
 */
#ifndef AMINDS_AM_DISK_MEDIUM_H
#define AMINDS_AM_DISK_MEDIUM_H

#include <stdint.h>

/*
 * 80 cylinders x 2 heads x 11 sectors x 512 bytes = 901,120 bytes.
 *
 * SOURCED THREE TIMES OVER, which is why no convention is needed here:
 * AHRM node0006 ("80 track, double sided, and formatted as 11 sectors
 * per track, 512 bytes per sector"), RKRM: Devices node00DF ("tracks
 * that are NUMSECS (11) sectors of TD_SECTOR (512) usable data bytes
 * ... 2 tracks per cylinder (2 heads) and 80 cylinders per disk"), and
 * devices/trackdisk.h's own NUMSECS/TD_SECTOR. The desk check on the
 * real Wb13_1.adf - read in place, never copied - found exactly this
 * size (docs/sources/adf_bootblock_desk_check.txt).
 *
 * G4 (hypothesis) is what makes the FILE that shape: offset =
 * (2*cyl + side) * 11 * 512 + sector * 512. The primary sources give
 * trackdisk's own logical byte stream; that the ADF is that stream in
 * order, with the two heads of a cylinder in turn, is the reading.
 */
#define AM_DISK_MEDIUM_CYLINDERS     80u
#define AM_DISK_MEDIUM_SIDES          2u
#define AM_DISK_MEDIUM_SECTORS       11u
#define AM_DISK_MEDIUM_SECTOR_BYTES 512u
#define AM_DISK_MEDIUM_BYTES        901120u

typedef struct am_disk_medium {
    /* The image, ADF order (G4). The caller fills it before insert. */
    uint8_t  bytes[AM_DISK_MEDIUM_BYTES];
    /*
     * Advanced ONLY when a decoded guest write actually changes a byte
     * of `bytes` (D5.3) - never on a write that rewrites identical
     * content, never at insert, eject or reset, and never by the
     * machine for any other reason. A caller records its value after a
     * load or a write-back and compares against that mark; the machine
     * holds no mark of its own.
     */
    uint32_t generation;
} am_disk_medium_t;

#endif /* AMINDS_AM_DISK_MEDIUM_H */
