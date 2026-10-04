#!/usr/bin/env python3
"""R0529 Gate 0: mechanical citation check (Manifest 6.4: a citation to a document
that does not carry the claim is blocking). Every quotation the research record
attributes to a node is looked up in that node's text (tags stripped, entities
decoded, whitespace collapsed). A quotation written with an ellipsis is checked
segment by segment. Exit status 1 on any miss. Reads only gate0_scratch/nodes/
(public documentation text pinned in SHA256SUMS) and R0462's recorded source file."""
import html, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
NODES = os.path.join(HERE, "nodes")
R0462 = os.path.join(HERE, "..", "..", "..", "R0462_Drive_And_Medium", "docs", "sources",
                     "rkrm_devices_disk_format_and_trackdisk.txt")

def flat(path):
    raw = open(path, "rb").read().decode("latin-1")
    txt = re.sub(r"<[^>]*>", " ", raw)
    txt = html.unescape(txt)
    return re.sub(r"\s+", " ", txt)

# (file, quotation)
Q = [
 ("ahrm_node018F.html", "Disk has been removed from the drive. The signal goes low whenever a disk is removed. It remains low until a disk is inserted AND a step pulse is received."),
 ("ahrm_node018F.html", "After turning on the motor, software must further wait for one half second (500ms), or for the DSKRDY* line to go low."),
 ("ahrm_node0110.html", "Flop is reset when drive is selected and the head stepped, but only if a disk is installed."),
 ("ahrm_node0110.html", "If motor on, indicates disk installed and up to speed."),
 ("ahrm_node01AA.html", "whenever there is no diskette in the drive"),
 ("ahrm_node01AA.html", "the latch will not reset if there is no diskette installed"),
 ("ahrm_node01AA.html", "When a disk drive's motor is on, this line indicates the selected disk is installed and rotating at speed."),
 ("ahrm_node01AA.html", "This signal causes a selected drive to start writing data (provided by DKWDB-) onto the disk."),
 ("ahrm_node01AA.html", "The data is only written when DKWEB- is active (low). Data is written only to selected drives."),
 ("ahrm_node0117.html", "PA2.. CHNG* disk change*"),
 ("ahrm_node0192.html", "As each data word is transferred, the length value is decremented. After each transfer occurs, the value of the pointer is incremented."),
 ("ahrm_node0192.html", "When the length value counts down to 0, the transfer stops."),
 ("rkm_devices_node00E7.html", "the standard instructions to the user are that it is safe to remove a disk if, and only if, the motor is off (that is, if the disk light is off)"),
 ("rkm_devices_node00E7.html", "turning the motor off is the programmer's responsibility"),
 ("rkm_devices_node00E6.html", "force data out to the disk before turning the motor off"),
 ("rkm_devices_node00E2.html", "If the data in the current track buffer has been modified, it is written out to the disk before a new track is read in for modification."),
 ("rkm_devices_node00F0.html", "incremented each time the disk is inserted or removed"),
 ("rkm_devices_node00DE.html", "will be returned with a characteristic error (TDERR_DiskChange)"),
 ("rkm_devices_node00EC.html", "zero if a disk is currently in the drive and nonzero if the drive has no disk"),
 ("rkm_devices_node00FA.html", "Disk has been changed or is not currently present"),
 ("rkm_devices_node00F4.html", "will be Cause()'ed when a disk insert or remove occurs"),
 ("autodocs2_node0521.html", "ETD_UPDATE command checks for diskchange"),
 ("autodocs2_node0521.html", "flushed out to the disk"),
 ("autodocs2_node005B.html", "no disk in the drive"),
 ("rkm_libraries_node01E1.html", "When the user inserts or removes a floppy disk from any drive, Intuition will send one of these message types."),
 ("rkm_devices_node007E.html", "The system floppy drives are polled for new disks."),
 ("amigamail_node0064.html", "The DiskChange command uses the ACTION_INHIBIT packet"),
 ("amigamail_node0064.html", "ACTION_DISK_CHANGE"),
 ("autodocs2_node0212.html", "Please insert volume %s in any drive."),
]

bad = 0
cache = {}
for fn, quote in Q:
    if fn not in cache:
        cache[fn] = flat(os.path.join(NODES, fn))
    segs = [x.strip() for x in quote.split("…")]
    ok = all(seg in cache[fn] for seg in segs)
    print(("[PASS] " if ok else "[FAIL] ") + fn + " :: " + quote[:90])
    bad += 0 if ok else 1

# the edition note (R0462's recorded text)
t = re.sub(r"\s+", " ", open(R0462, encoding="utf-8").read())
for quote in ["updated for Release 2 (Kickstart V36 and up)", "most of the material and example programs are also compatible with version 1.3"]:
    ok = quote in t
    print(("[PASS] " if ok else "[FAIL] ") + "R0462 sources/rkrm_devices...txt :: " + quote)
    bad += 0 if ok else 1

print("quotations checked: %d, failures: %d" % (len(Q) + 2, bad))
sys.exit(1 if bad else 0)
