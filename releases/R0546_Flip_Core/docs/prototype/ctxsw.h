/* minimal aarch64 coroutine switch (no signal-mask syscall): prototype only, host aarch64 */
#include <stdint.h>
typedef struct { uint64_t r[14]; uint64_t sp; uint64_t d[8]; } co_t;   /* x19-x30 (12) + x30 slot, sp, d8-d15 */
void co_switch(co_t *from, co_t *to);
__asm__(
".text\n.global co_switch\nco_switch:\n"
"  stp x19, x20, [x0, #0]\n  stp x21, x22, [x0, #16]\n  stp x23, x24, [x0, #32]\n  stp x25, x26, [x0, #48]\n"
"  stp x27, x28, [x0, #64]\n  stp x29, x30, [x0, #80]\n  mov x9, sp\n  str x9, [x0, #112]\n"
"  stp d8, d9, [x0, #120]\n  stp d10, d11, [x0, #136]\n  stp d12, d13, [x0, #152]\n  stp d14, d15, [x0, #168]\n"
"  ldp x19, x20, [x1, #0]\n  ldp x21, x22, [x1, #16]\n  ldp x23, x24, [x1, #32]\n  ldp x25, x26, [x1, #48]\n"
"  ldp x27, x28, [x1, #64]\n  ldp x29, x30, [x1, #80]\n  ldr x9, [x1, #112]\n  mov sp, x9\n"
"  ldp d8, d9, [x1, #120]\n  ldp d10, d11, [x1, #136]\n  ldp d12, d13, [x1, #152]\n  ldp d14, d15, [x1, #168]\n"
"  ret\n");
