/*
 * amcheck.c
 *
 * R0001 placeholder program. It does not emulate anything: its only job
 * is to prove that the toolchain, compiler flags and build system
 * defined in R0001 work end-to-end, on a clean checkout, without manual
 * steps.
 *
 * Real emulator source code begins in R0002.
 */
#include <stdio.h>

#define AMINDS_RELEASE "R0001_Project_Foundation"

int main(void)
{
    printf("Aminds - Virtual Amiga Platform\n");
    printf("Build check OK - Release: %s\n", AMINDS_RELEASE);
    return 0;
}
