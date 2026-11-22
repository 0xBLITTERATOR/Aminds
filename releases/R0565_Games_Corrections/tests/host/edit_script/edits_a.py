import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
edit("src/machine/am_chipset.c", """         * `dsk_synced` CLEARS WITH `dsk_active` AND ONLY WITH IT
         * (ADR-0031 D1/D3): here on a disarming write, and at
         * completion. It is deliberately NOT cleared on the arming
         * write - a re-arm that never passed through a bit-15-clear
         * write has not been through the manual's sequence, and
         * inventing a clear for it would answer a question no source
         * asks.
         */""", """         * `dsk_synced` CLEARS WITH `dsk_active` AND ONLY WITH IT
         * (ADR-0031 D1/D3): here on a disarming write, and at
         * completion. It is deliberately NOT cleared on the arming
         * write - a re-arm that never passed through a bit-15-clear
         * write has not been through the manual's sequence, and
         * inventing a clear for it would answer a question no source
         * asks.
         * [R0565 (ADR-0031 Amendment A3, RATIFIED 2026-11-22; CC-42):
         * the arming write still clears nothing, but the STARTING
         * write - bit 15 now and before, node0192 step 4, "This
         * actually starts the DMA" - clears `dsk_synced` too, a start
         * written over a running transfer included (CC-42). The match
         * that starts a WORDSYNC read (node0194, node0195) belongs to a
         * started DMA: one seen while disarmed or only armed opens
         * nothing that survives the start (Pang). DSKSYN in INTREQ is
         * unchanged (set at every match), and the gate still survives a
         * DMACON suspend.]
         */""")
edit("src/machine/am_chipset.c", """                chipset->dsk_active = 1u;
                /*
                 * R0464 (A1.2 item 5) - LENGTH 0 KEEPS ITS RATIFIED""", """                chipset->dsk_active = 1u;
                chipset->dsk_synced = 0u;   /* R0565 (ADR-0031 A3, CC-42): the starting write closes the WORDSYNC gate */
                /*
                 * R0464 (A1.2 item 5) - LENGTH 0 KEEPS ITS RATIFIED""")
edit("src/machine/am_chipset.c", """                 * NOT CLEARED HERE: `dsk_synced` (ratified, below), and""",
     """                 * NOT CLEARED HERE: `dsk_synced` (ratified, below), and
                 * [R0565 (ADR-0031 A3): `dsk_synced` IS cleared by this
                 * starting write, just above - CC-42; still not by the
                 * arming write]""")
edit("src/machine/am_chipset.c", """         * dsk_synced is set at EVERY match, whatever WORDSYNC says -
         * ADR-0031 D1's own wording ("set at the sync match") - and
         * being uniform costs nothing, because nothing reads the field
         * unless WORDSYNC is on.""", """         * dsk_synced is set at EVERY match, whatever WORDSYNC says -
         * ADR-0031 D1's own wording ("set at the sync match") - and
         * being uniform costs nothing, because nothing reads the field
         * unless WORDSYNC is on. [R0565 (ADR-0031 A3, CC-42): a match
         * seen before the transfer STARTS no longer opens the gate for
         * it - the starting DSKLEN write clears `dsk_synced`.]""")
edit("include/aminds/am_chipset.h", """     *               DSKSYNC match, cleared WITH dsk_active and at no
     *               other time - so it SURVIVES a DMACON suspend and a""", """     *               DSKSYNC match, cleared WITH dsk_active and at no
     *               other time [R0565: and by a starting DSKLEN write
     *               (ADR-0031 A3, CC-42)] - so it SURVIVES a DMACON suspend and a""")
print("A ok", root)
