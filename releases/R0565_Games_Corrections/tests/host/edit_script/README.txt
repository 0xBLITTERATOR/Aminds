R0565 Gate 3 - THE EDIT SCRIPT. The seven corrections A-G were written by these scripts, applied in apply_all.sh's order to a tree root
holding src/machine and include/aminds: once to main 09482676's new machine (src/, include/) and once to the Reference's base sequence (the
named commit 8aa205e5 plus the seven earlier patches), which gave reference/ and so reference/corrections/R0565_games_corrections.patch -
the same text in both trees (spec J item 7; R0563's method). They also cut CS7's declared hunks (../declared/) against 09558f1d plus every
earlier declared hunk. Each edit is an anchored replacement that must match exactly once (edit_lib.py), so a script that no longer applies
fails loudly. goldens_r0565.sh uses them to build R-noG (without edits_g) and R-noGC (without edits_c, edits_c_hdr and edits_g).
instrument.py is the goldens' scratch instrument (never committed as code in src/ or reference/).
