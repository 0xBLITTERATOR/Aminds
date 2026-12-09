/*
 * am_pa_coef.h - R0583 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: assembly, forma B (Recommended)", "a: ratifico (Recommended)";
 * releases/R0583_NEON_Paths/specs/neon_paths.md revision 4, NP-4.2, NP-5.8 (c)). PRIVATE to src/machine.
 *
 * THE ONE TEXT OF ADR-0045 Amendment A1's FILTER NUMBERS, read by two languages: am_paula.c writes its C tables (k_aud_flt_bq, k_aud_flt_op)
 * from these macros, and am_pa_neon.S writes its coefficient pool from the same macros through the C preprocessor, so the two can never
 * diverge. They are plain integer literals because an assembler cannot evaluate a C cast or an int64_t shift; the numbers are R0498's,
 * unchanged, moved here from am_paula.c's initialisers. The tables themselves, AUD_FLT_RND (a C int64_t expression) and the cadence's
 * _Static_assert stay in am_paula.c beside the arithmetic that uses them (Gate 3 D-3: the smaller change; every reader of those lines in
 * am_paula.c keeps reading them there). Their derivation - the Q30 rendering, unity DC gain, the denominators rounded first - is the comment
 * above the tables in am_paula.c.
 */
#ifndef AM_PA_COEF_H
#define AM_PA_COEF_H

#define AUD_FLT_Q      30
#define AUD_FLT_SHIFT  12

/* section 0 (Q = 0.6180339887): b0, b1, b2, a1, a2 */
#define AM_PA_K_BQ0_B0      58541099
#define AM_PA_K_BQ0_B1     117082200
#define AM_PA_K_BQ0_B2      58541099
#define AM_PA_K_BQ0_A1  (-1262928566)
#define AM_PA_K_BQ0_A2     423351140
/* section 1 (Q = 1.6180339887): b0, b1, b2, a1, a2 */
#define AM_PA_K_BQ1_B0      72022117
#define AM_PA_K_BQ1_B1     144044236
#define AM_PA_K_BQ1_B2      72022117
#define AM_PA_K_BQ1_A1  (-1553759504)
#define AM_PA_K_BQ1_A2     768106150
/* the real pole: b of the CURRENT input, b of the PREVIOUS input, a1 */
#define AM_PA_K_OP_B0      242206115
#define AM_PA_K_OP_B1      242206114
#define AM_PA_K_OP_A1   (-589329595)

#endif /* AM_PA_COEF_H */
