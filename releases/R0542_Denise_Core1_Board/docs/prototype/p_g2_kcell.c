#include <stdint.h>
#include <stdatomic.h>
#define NHIST 150
typedef struct {
    _Alignas(128) _Atomic uint64_t seq;
    _Atomic uint64_t replays, bticks, bcycles, ev[6], worst_ticks, worst_cycles;
    _Atomic uint32_t probe, pmceid0;
    _Atomic uint32_t hist[NHIST];
} k_cell_t;
typedef struct { uint64_t replays, bticks, bcycles, ev[6], worst_ticks, worst_cycles; uint32_t probe, pmceid0; uint32_t hist[NHIST]; } k_priv_t;
k_cell_t g_k_cell;
k_priv_t g_k_priv;
/* writer: core 1 only; no read-modify-write of seq (single writer: a plain load, a plain store) */
__attribute__((noinline)) void k_publish(void)
{
    uint64_t s = atomic_load_explicit(&g_k_cell.seq, memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.seq, s + 1u, memory_order_relaxed);   /* odd */
    atomic_thread_fence(memory_order_release);
    atomic_store_explicit(&g_k_cell.replays, g_k_priv.replays, memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.bticks, g_k_priv.bticks, memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.bcycles, g_k_priv.bcycles, memory_order_relaxed);
    for (int i = 0; i < 6; i++) atomic_store_explicit(&g_k_cell.ev[i], g_k_priv.ev[i], memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.worst_ticks, g_k_priv.worst_ticks, memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.worst_cycles, g_k_priv.worst_cycles, memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.probe, g_k_priv.probe, memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.pmceid0, g_k_priv.pmceid0, memory_order_relaxed);
    for (int i = 0; i < NHIST; i++) atomic_store_explicit(&g_k_cell.hist[i], g_k_priv.hist[i], memory_order_relaxed);
    atomic_store_explicit(&g_k_cell.seq, s + 2u, memory_order_release);   /* even */
}
/* reader: core 0 */
__attribute__((noinline)) int k_snapshot(k_priv_t *out)
{
    for (int r = 0; r < 8; r++) {
        uint64_t s1 = atomic_load_explicit(&g_k_cell.seq, memory_order_acquire);
        if (s1 & 1u) continue;
        out->replays = atomic_load_explicit(&g_k_cell.replays, memory_order_relaxed);
        out->bticks = atomic_load_explicit(&g_k_cell.bticks, memory_order_relaxed);
        out->bcycles = atomic_load_explicit(&g_k_cell.bcycles, memory_order_relaxed);
        for (int i = 0; i < 6; i++) out->ev[i] = atomic_load_explicit(&g_k_cell.ev[i], memory_order_relaxed);
        out->worst_ticks = atomic_load_explicit(&g_k_cell.worst_ticks, memory_order_relaxed);
        out->worst_cycles = atomic_load_explicit(&g_k_cell.worst_cycles, memory_order_relaxed);
        out->probe = atomic_load_explicit(&g_k_cell.probe, memory_order_relaxed);
        out->pmceid0 = atomic_load_explicit(&g_k_cell.pmceid0, memory_order_relaxed);
        for (int i = 0; i < NHIST; i++) out->hist[i] = atomic_load_explicit(&g_k_cell.hist[i], memory_order_relaxed);
        atomic_thread_fence(memory_order_acquire);
        if (atomic_load_explicit(&g_k_cell.seq, memory_order_relaxed) == s1) return 1;
    }
    return 0;
}
/* ee: its own cell */
typedef struct { _Alignas(128) _Atomic uint64_t ee; } ee_cell_t;
ee_cell_t g_ee;
__attribute__((noinline)) void k_ee_inc(void)
{
    atomic_store_explicit(&g_ee.ee, atomic_load_explicit(&g_ee.ee, memory_order_relaxed) + 1u, memory_order_relaxed);
}
