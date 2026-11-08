#include <stdint.h>
#include <stdio.h>
int main(void){ static const uint8_t k[32]={0,1,28,2,29,14,24,3,30,22,20,15,25,17,4,8,31,27,13,23,21,19,16,7,26,12,18,6,11,5,10,9};
 int bad=0; for(uint32_t b=0;b<32;b++){ uint32_t x=1u<<b; if(k[(uint32_t)(x*0x077CB531u)>>27]!=b) bad++; }
 for(uint32_t h=1;h<65536;h++){ uint32_t hm=h; unsigned seen=0; while(hm){ unsigned i=k[(uint32_t)((hm&(0u-hm))*0x077CB531u)>>27]; if(!(h&(1u<<i))) bad++; seen|=1u<<i; hm&=hm-1u;} if(seen!=h) bad++; }
 printf("de Bruijn check: %d bad of 32 single bits and 65535 masks\n",bad); return bad!=0; }
