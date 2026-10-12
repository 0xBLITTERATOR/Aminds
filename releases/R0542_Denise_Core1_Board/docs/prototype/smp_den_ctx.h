/* PROTOTYPE (R0542 Gate 1, scratch only): the descriptor core 0 fills before smp_rpi4_release_all (ADR-0081 D3). */
#include <stdint.h>
typedef struct { uint64_t pub, repl, cores; } smp_den_ctx_t;
extern smp_den_ctx_t g_den_ctx;
