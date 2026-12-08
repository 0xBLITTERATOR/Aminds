/* kern_board.c - wrappers so the board compiler emits each Denise word kernel as its own symbol (static instruction counts).
 * -DDK_NO_NEON builds the scalar kernel as the image would (with -mgeneral-regs-only). */
#include <stdint.h>
#include <string.h>
#ifndef DK_NO_NEON
#include <arm_neon.h>
#endif
#include "den_kernels.h"
void k_s1(const uint16_t *w, unsigned shown, const ptab_t *pt, kw_out_t *o) { s1_word(w, shown, pt, o); }
void k_build(ptab_t *t, const uint16_t *c, int ehb) { build_ptab(t, c, ehb); }
#ifndef DK_NO_NEON
void k_n1(const uint16_t *w, unsigned shown, const ptab_t *pt, kw_out_t *o) { n1_word(w, shown, pt, o); }
void k_n2(const uint16_t *w, unsigned shown, const ptab_t *pt, kw_out_t *o) { n2_word(w, shown, pt, o); }
#endif
