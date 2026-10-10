.text
movi v0.16b, #0
eor v0.16b, v0.16b, v1.16b
ld1 {v0.4s}, [x0]
fcmp s0, s1
scvtf d0, x0
fneg d0, d1
umov w0, v0.s[1]
ldp q0, q1, [x0]
stp d8, d9, [sp]
ins v0.s[1], w0
fmov x0, d0
mov v0.16b, v1.16b
cnt v0.8b, v0.8b
addv b0, v0.16b
ldr h0, [x0]
str b1, [x0]
fcsel d0, d1, d2, eq
fadd s0, s1, s2
dup v0.4s, w0
ldr q31, [x0, #16]
fmadd d0, d1, d2, d3
eor v16.16b, v16.16b, v17.16b
stp d14, d15, [sp]
ldp q20, q21, [x0]
fmsub s29, s28, s27, s26
movi v30.16b, #0
ld1 {v31.4s}, [x0]
mov v10.16b, v11.16b
fabs d9, d8
st1 {v12.4s}, [x0]
fneg d19, d18
mrs x0, fpcr
msr fpsr, x0
mrs x1, cpacr_el1
msr cptr_el2, x2
mrs x3, s3_0_c15_c2_0
sub sp, sp, #0xd0
b 1f
1: bl 2f
2: ldr x0, 2b
cbz x1, 2b
tbnz w0, #3, 2b
add x0, x1, w2, uxtw #2
dsb sy
add x10, x11, x12
mov x29, sp
ldp x29, x30, [sp]
cmp w21, w22
