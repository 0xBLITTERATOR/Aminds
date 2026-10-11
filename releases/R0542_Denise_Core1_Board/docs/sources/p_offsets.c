#include <stddef.h>
#include <stdio.h>
#include "aminds/am_machine.h"
int main(void){
 printf("sizeof %zu\n", sizeof(am_machine_t));
 printf("cores %zu pub %zu\n", offsetof(am_machine_t,cores), offsetof(am_machine_t,cores)+offsetof(am_cores_t,P));
 printf("denise %zu repl %zu\n", offsetof(am_machine_t,denise), offsetof(am_machine_t,denise)+offsetof(am_denise_t,replayed_serial));
 return 0; }
