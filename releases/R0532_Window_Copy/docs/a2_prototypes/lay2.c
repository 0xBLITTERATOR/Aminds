#include <stdio.h>
#include <stddef.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
int main(void){
 printf("den_off=%zu\nden_line=%zu\nden_code=%zu\nden_spr=%zu\nring=%zu\nring_stride=%zu\nrow_colour=%zu\nrow_code=%zu\nrow_spr=%zu\npres_stride=%zu\npres_colour=%zu\nden_line_stride=%zu\n",
  offsetof(am_machine_t,denise),offsetof(am_denise_t,den_line),offsetof(am_denise_t,den_code),offsetof(am_denise_t,den_spr),offsetof(am_denise_t,ring),sizeof(am_den_row_t),
  offsetof(am_den_row_t,colour),offsetof(am_den_row_t,code),offsetof(am_den_row_t,spr),sizeof(am_pres_row_t),offsetof(am_pres_row_t,colour),sizeof(((am_denise_t*)0)->den_line[0]));
 return 0;}
