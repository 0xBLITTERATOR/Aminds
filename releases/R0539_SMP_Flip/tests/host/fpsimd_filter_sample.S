// R0539 (specs/smp_flip.md 4.1, rev 2 C4): the filter's sample - 48 instructions, assembled with the cross compiler and disassembled by fpsimd_filter_test.sh.
// Each line is classified by its comment: FP = the filter must print it (31), ok = it must not (17). The classes are written here, from the
// architecture, not read off the filter. The ten FP lines with registers numbered 9-31 and the four clean lines with x10-x29/w21/w22 are the
// rev 2 additions: only the register rule catches them, and a mutant that drops a range of the number alternation is killed by them.
.text
movi v0.16b, #0                             // FP
eor v0.16b, v0.16b, v1.16b                  // FP
ld1 {v0.4s}, [x0]                           // FP
fcmp s0, s1                                 // FP
scvtf d0, x0                                // FP
fneg d0, d1                                 // FP
umov w0, v0.s[1]                            // FP
ldp q0, q1, [x0]                            // FP
stp d8, d9, [sp]                            // FP
ins v0.s[1], w0                             // FP
fmov x0, d0                                 // FP
mov v0.16b, v1.16b                          // FP
cnt v0.8b, v0.8b                            // FP
addv b0, v0.16b                             // FP
ldr h0, [x0]                                // FP
str b1, [x0]                                // FP
fcsel d0, d1, d2, eq                        // FP
fadd s0, s1, s2                             // FP
dup v0.4s, w0                               // FP
ldr q31, [x0, #16]                          // FP
fmadd d0, d1, d2, d3                        // FP
eor v16.16b, v16.16b, v17.16b               // FP
stp d14, d15, [sp]                          // FP
ldp q20, q21, [x0]                          // FP
fmsub s29, s28, s27, s26                    // FP
movi v30.16b, #0                            // FP
ld1 {v31.4s}, [x0]                          // FP
mov v10.16b, v11.16b                        // FP
fabs d9, d8                                 // FP
st1 {v12.4s}, [x0]                          // FP
fneg d19, d18                               // FP
mrs x0, fpcr                                // ok
msr fpsr, x0                                // ok
mrs x1, cpacr_el1                           // ok
msr cptr_el2, x2                            // ok
mrs x3, s3_0_c15_c2_0                       // ok
sub sp, sp, #0xd0                           // ok
b 1f                                        // ok
1: bl 2f                                    // ok
2: ldr x0, 2b                               // ok
cbz x1, 2b                                  // ok
tbnz w0, #3, 2b                             // ok
add x0, x1, w2, uxtw #2                     // ok
dsb sy                                      // ok
add x10, x11, x12                           // ok
mov x29, sp                                 // ok
ldp x29, x30, [sp]                          // ok
cmp w21, w22                                // ok
