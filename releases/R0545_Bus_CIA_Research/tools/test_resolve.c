/* r0545 scratch: runs the exhaustive resolve_cycle equivalence (fast against the window scan) over all 2^24 addresses */
#include <stdio.h>
extern unsigned long long r0545_resolve_selftest(void);
int main(void) { unsigned long long bad = r0545_resolve_selftest(); printf("resolve_cycle fast vs scan: %llu mismatches over 16,777,216 addresses\n", bad); return bad != 0; }
