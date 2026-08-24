# Bare-Metal Target Validation — Not Applicable

Host-side CPU model only: no HAL, bootstrap or platform surface.

Recorded from Gate 3 rather than assumed: the layer will first meet
real hardware indirectly, whenever a target-side release executes
68000 code using MOVE's memory-destination quadrant. The two things no
host test can reach are the PC-relative base rule (invisible while
MOVE is the layer's only client, because a PC-relative mode can only
be a MOVE source) and the per-operand side-effect commit under a real
bus fault. Whether and when to exercise those on hardware is
Francesco's determination; Bare-Metal Target Validation on physical
hardware is performed by him alone.
