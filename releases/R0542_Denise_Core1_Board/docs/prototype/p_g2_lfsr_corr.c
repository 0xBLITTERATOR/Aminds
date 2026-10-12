/* R0542 Gate 1 revision 2 (N5): mean and lag-1 correlation of d = lfsr % 4697 over 10^8 draws, the LFSR of ADR-0081 D13.3 */
#include <stdio.h>
#include <stdint.h>
int main(void){
    uint32_t x = 0xACE1u; const uint64_t N = 100000000ull;
    double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0; double prev = -1; uint64_t n = 0;
    for (uint64_t i = 0; i < N; i++) {
        x = (x >> 1) ^ (-(x & 1u) & 0x80200003u);
        double d = (double)(x % 4697u);
        sa += d; saa += d * d;
        if (prev >= 0) { sab += prev * d; sb += prev; sbb += prev * prev; n++; }
        prev = d;
    }
    double mean = sa / N, var = saa / N - mean * mean;
    double c = (sab / n - (sb / n) * (sa / N)) / var;  /* approx lag-1 autocorrelation */
    printf("draws %llu mean %.1f lag1 %.3f\n", (unsigned long long)N, mean, c);
    printf("span at 1.507 GHz: %.0f cycles; at 1.500 GHz: %.0f cycles; 2^17 = 131072\n", 4696.0 * 27.910, 4696.0 * 1500.0 / 54.0);
    return 0;
}
