# scratch-only instrument (never committed): per-250-field-bin histogram of the cores worker's per-replay thread CPU time
import sys
p = sys.argv[1] + "/tools/refexport/rx_cores.c"
s = open(p).read()
a = "static void rx_rcm(uint64_t t0, uint64_t t1)\n{\n"
b = '''#define RXC_NB 64
#define RXC_HB 2048
static uint64_t rxc_h[RXC_NB][RXC_HB], rxc_sum[RXC_NB], rxc_n[RXC_NB], rxc_max[RXC_NB];
static void rxc_note(uint64_t d)
{
    uint64_t idx = atomic_load(&g_rx.replays) / (312u * 250u);
    uint64_t hb = d / 100u;
    if (idx >= RXC_NB) idx = RXC_NB - 1;
    if (hb >= RXC_HB) hb = RXC_HB - 1;
    rxc_h[idx][hb]++; rxc_sum[idx] += d; rxc_n[idx]++; if (d > rxc_max[idx]) rxc_max[idx] = d;
}
static void rxc_print(FILE *log)
{
    for (int i = 0; i < RXC_NB; i++) {
        uint64_t n = rxc_n[i], c = 0, p50 = 0, p90 = 0, p99 = 0, p999 = 0;
        if (!n) continue;
        for (int h = 0; h < RXC_HB; h++) {
            c += rxc_h[i][h];
            if (!p50 && c * 100 >= n * 50) p50 = (uint64_t)h * 100;
            if (!p90 && c * 100 >= n * 90) p90 = (uint64_t)h * 100;
            if (!p99 && c * 100 >= n * 99) p99 = (uint64_t)h * 100;
            if (!p999 && c * 1000 >= n * 999) p999 = (uint64_t)h * 100;
        }
        fprintf(log, "rxcost bin %d fields %d-%d replays %llu mean_ns %llu p50 %llu p90 %llu p99 %llu p999 %llu max %llu\\n", i, i * 250, i * 250 + 249,
                (unsigned long long)n, (unsigned long long)(rxc_sum[i] / n), (unsigned long long)p50, (unsigned long long)p90, (unsigned long long)p99,
                (unsigned long long)p999, (unsigned long long)rxc_max[i]);
    }
}
'''
assert s.count(a) == 1
s = s.replace(a, b + a + "    rxc_note(t1 - t0);\n")
c = '    if (log && atomic_load(&g_rx.clock_fail)) fprintf(log, "rx_cores: FAIL host-clock-read'
assert s.count(c) == 1
s = s.replace(c, "    if (log) rxc_print(log);\n" + c)
open(p, "w").write(s)
