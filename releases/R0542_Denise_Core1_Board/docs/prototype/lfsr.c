#include <stdio.h>
#include <stdint.h>
int main(void){ uint32_t s=0xACE1u, x=s; uint64_t n=0; do { x = (x>>1) ^ (-(x&1u) & 0x80200003u); n++; } while (x!=s && n<5000000000ull); printf("period %llu (2^32-1 = 4294967295)\n",(unsigned long long)n);
 /* first 8 delays */ x=s; for(int i=0;i<8;i++){ x=(x>>1)^(-(x&1u)&0x80200003u); printf("%u ", x%4697u);} printf("\n"); return 0; }
