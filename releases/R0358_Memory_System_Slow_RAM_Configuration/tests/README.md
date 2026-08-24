# R0358 — Test Strategy

test_memory_map.c: group 1's $C00000 row probe rewritten (expired by
the configuration, trail kept); group 7's sizeof bounds now include
the slow window; new group 11 (two functions - the window and its
conventions on both paths, masking, the $C7FFFF seam, overlay
non-interaction; and the composed-machine probes: 0-CCK seeding and
the odd-slot 3-CCK ARBITRATED pin). Equality completeness: the four
machine-suite state-equality helpers and the 38 inline determinism
sites gained the slow window. Frame budget: three functions
static-converted (roxl/roxr equivalence, boundary_poll determinism) -
the guard itself unchanged.
