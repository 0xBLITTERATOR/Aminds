/*
 * vecmem.h - flat memory for R0367's reference-vector harness.
 * See vecmem.c for why this exists and what it deliberately gives up.
 */
#ifndef AMINDS_TESTS_VECMEM_H
#define AMINDS_TESTS_VECMEM_H

#include <stdint.h>

#define VECMEM_SIZE 0x01000000u   /* the whole 24-bit physical space */
#define VECMEM_MASK 0x00FFFFFFu

void vecmem_clear(void);
void vecmem_write8(uint32_t address, uint8_t value);
uint8_t vecmem_read8(uint32_t address);

#endif /* AMINDS_TESTS_VECMEM_H */
