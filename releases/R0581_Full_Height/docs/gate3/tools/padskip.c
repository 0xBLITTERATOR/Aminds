#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static inline uint64_t now(void){uint64_t t;__asm__ volatile("isb\n\tmrs %0, cntvct_el0":"=r"(t)::"memory");return t;}
static void draw(uint8_t *b){ for(uint32_t r=0;r<568;r++){ uint32_t *p=(uint32_t*)(b+(size_t)r*3136); for(uint32_t x=0;x<752;x++) p[x]=r*x+1; } }
static void clean_whole(uint8_t *b){ uintptr_t p=(uintptr_t)b,e=p+568u*3136u; __asm__ volatile("dsb sy":::"memory"); for(;p<e;p+=64) __asm__ volatile("dc cvac, %0"::"r"(p):"memory"); __asm__ volatile("dsb sy":::"memory"); }
static void clean_skip(uint8_t *b){ __asm__ volatile("dsb sy":::"memory"); for(uint32_t r=0;r<568;r++){ uintptr_t p=(uintptr_t)b+(uintptr_t)r*3136u,e=p+752u*4u; for(;p<e;p+=64) __asm__ volatile("dc cvac, %0"::"r"(p):"memory"); } __asm__ volatile("dsb sy":::"memory"); }
int main(void){
  uint8_t *b=aligned_alloc(64,572u*3136u); memset(b,0,572u*3136u); clean_whole(b);
  uint64_t tw=0,ts=0,td=0; int N=400;
  for(int k=0;k<N;k++){ uint64_t t0=now(); draw(b); uint64_t t1=now(); clean_whole(b); uint64_t t2=now(); draw(b); uint64_t t3=now(); clean_skip(b); uint64_t t4=now(); td+=(t1-t0)+(t3-t2); tw+=t2-t1; ts+=t4-t3; }
  printf("draw %.1f us, clean whole %.1f us, clean skip-pad %.1f us (per field, mean of %d, 24 MHz ticks)\n", td/(2.0*N)/24.0, tw/(double)N/24.0, ts/(double)N/24.0, N);
  printf("skip/whole = %.3f; saving = %.1f %% of the clean\n", ts/(double)tw, 100.0*((double)tw-(double)ts)/(double)tw);
  return 0; }
