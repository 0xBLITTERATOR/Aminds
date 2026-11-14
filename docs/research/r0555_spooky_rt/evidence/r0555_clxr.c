/* R0555 Gate 0 RESEARCH (scratch, not committed): every CPU read of CLXDAT, as "frame vpos", to stderr */
#include <stdio.h>
void r0555_clxr(unsigned frame, unsigned vpos) { fprintf(stderr, "CLXR %u %u\n", frame, vpos); }
