/* R0551 Gate 1 revision, C4: the compiler's figures for am_denise_t and am_machine_t (scratch; the headers are read, never edited in the tree).
 * -DLAYOUT_A: den_hist[6] replaced in place by am_den_dl_t den_dl (48 bytes);  -DLAYOUT_B: den_dl added after cont_n, den_hist kept;  neither: today.  -DAM_CORES: the cores layout. */
#include <stdio.h>
#include <stddef.h>
#include "aminds/am_machine.h"
#if defined(LAYOUT_A)
#  define NEWF den_dl
#  define LASTEND (offsetof(am_denise_t,cont_n)+2)
#elif defined(LAYOUT_B)
#  define NEWF den_dl
#  define LASTEND (offsetof(am_denise_t,den_dl)+sizeof(am_den_dl_t))
#else
#  define NEWF den_hist
#  define LASTEND (offsetof(am_denise_t,cont_n)+2)
#endif
int main(void){
  printf("%s: sizeof(am_denise_t) %zu | %s at %zu | den_sr at %zu | the last own field ends at %zu | sizeof(am_machine_t) %zu\n",
#ifdef AM_CORES
   "ON (AM_CORES)",
#else
   "OFF",
#endif
   sizeof(am_denise_t), 
#if defined(LAYOUT_A) || defined(LAYOUT_B)
   "den_dl",
#else
   "den_hist",
#endif
   offsetof(am_denise_t,NEWF), offsetof(am_denise_t,den_sr), (size_t)LASTEND, sizeof(am_machine_t));
#ifdef AM_CORES
  printf("   cell D (replayed_serial) at %zu, cell R (ring_r) at %zu, cell A (lock) at %zu, ring at %zu; slack before cell D: %zu\n",
    offsetof(am_denise_t,replayed_serial), offsetof(am_denise_t,ring_r), offsetof(am_denise_t,lock), offsetof(am_denise_t,ring),
    offsetof(am_denise_t,replayed_serial)-(size_t)LASTEND);
#else
  printf("   slack between the last own field and sizeof(am_denise_t): %zu\n", sizeof(am_denise_t)-(size_t)LASTEND);
#endif
#if defined(LAYOUT_A) || defined(LAYOUT_B)
  printf("   sizeof(am_den_dl_t) %zu, alignof %zu\n", sizeof(am_den_dl_t), _Alignof(am_den_dl_t));
#endif
  return 0;}
