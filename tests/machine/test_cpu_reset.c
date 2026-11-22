/*
 * test_cpu_reset.c
 *
 * Host-Side Automated Validation for R0003 - CPU Reset Sequence.
 * Same tiny dependency-free [PASS]/[FAIL] style as R0002's
 * test_machine_skeleton.c.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/* Test SSP/PC values. Deliberately distinct and non-zero so a bug that
 * swaps them, zeroes them, or reads the wrong address is caught. */
#define TEST_SSP 0x00123456u
#define TEST_PC  0x00ABCDEFu

static void seed_reset_vector(am_memory_t *memory)
{
    am_memory_write32(memory, 0x00000000u, TEST_SSP);
    am_memory_write32(memory, 0x00000004u, TEST_PC);
}

static void test_reset_reads_ssp_and_pc_from_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_reset_reads_ssp_and_pc_from_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    seed_reset_vector(&memory);

    CHECK(am_cpu_reset(&cpu, &memory) == AM_OK, "reset returns AM_OK");
    CHECK(cpu.ssp == TEST_SSP, "ssp equals the value seeded at address 0");
    CHECK(cpu.pc == TEST_PC, "pc equals the value seeded at address 4");
}

static void test_reset_sets_supervisor_mode_and_masks_interrupts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_reset_sets_supervisor_mode_and_masks_interrupts\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_cpu_reset(&cpu, &memory);
    CHECK(cpu.sr == 0x2700u,
          "sr is exactly 0x2700 (S=1, T=0, IPL=7) after reset");
}

static void test_reset_does_not_touch_data_and_address_registers(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int i;

    printf("test_reset_does_not_touch_data_and_address_registers\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    for (i = 0; i < 8; i++) {
        cpu.d[i] = 0xDEAD0000u + (uint32_t)i;
    }
    for (i = 0; i < 7; i++) {
        cpu.a[i] = 0xBEEF0000u + (uint32_t)i;
    }
    cpu.usp = 0xCAFEBABEu;

    am_cpu_reset(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u,
          "D0-D7 are unchanged by reset");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A0-A6 are unchanged by reset");
    CHECK(cpu.usp == 0xCAFEBABEu, "usp is unchanged by reset");
}

static void test_reset_is_idempotent(void)
{
    am_cpu_t once = {0};
    am_cpu_t twice = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_reset_is_idempotent\n");
    am_cpu_init(&once);
    am_cpu_init(&twice);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    seed_reset_vector(&memory_a);
    seed_reset_vector(&memory_b);

    CHECK(am_cpu_reset(&once, &memory_a) == AM_OK, "first reset returns AM_OK");
    CHECK(am_cpu_reset(&twice, &memory_b) == AM_OK, "first reset (2nd cpu) returns AM_OK");
    CHECK(am_cpu_reset(&twice, &memory_b) == AM_OK, "second reset (2nd cpu) returns AM_OK");
    CHECK(memcmp(&once, &twice, sizeof(once)) == 0,
          "one reset and two resets (unchanged memory) leave identical state");
}

static void test_reset_rejects_null_cpu(void)
{
    am_memory_t memory = {0};

    printf("test_reset_rejects_null_cpu\n");
    am_memory_init(&memory);
    CHECK(am_cpu_reset(NULL, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "reset with NULL cpu is rejected");
}

static void test_reset_rejects_null_memory(void)
{
    am_cpu_t cpu = {0};

    printf("test_reset_rejects_null_memory\n");
    am_cpu_init(&cpu);
    CHECK(am_cpu_reset(&cpu, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "reset with NULL memory is rejected");
}

static void test_reset_rejects_uninitialized_cpu(void)
{
    am_cpu_t cpu;
    am_memory_t memory = {0};

    printf("test_reset_rejects_uninitialized_cpu\n");
    memset(&cpu, 0, sizeof(cpu));
    am_memory_init(&memory);
    CHECK(am_cpu_reset(&cpu, &memory) == AM_ERROR_NOT_INITIALIZED,
          "reset on an uninitialized cpu is rejected, even with valid memory");
}

static void test_reset_rejects_uninitialized_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory;

    printf("test_reset_rejects_uninitialized_memory\n");
    am_cpu_init(&cpu);
    memset(&memory, 0, sizeof(memory));
    CHECK(am_cpu_reset(&cpu, &memory) == AM_ERROR_NOT_INITIALIZED,
          "reset with an uninitialized memory is rejected, even with valid cpu");
}

static void test_memory_read_write_roundtrip(void)
{
    am_memory_t memory = {0};
    uint32_t value = 0;

    printf("test_memory_read_write_roundtrip\n");
    am_memory_init(&memory);

    CHECK(am_memory_write32(&memory, 8, 0x11223344u) == AM_OK,
          "write32 returns AM_OK");
    CHECK(am_memory_read32(&memory, 8, &value) == AM_OK,
          "read32 returns AM_OK");
    CHECK(value == 0x11223344u, "read32 returns the written value");

    /* Verify big-endian byte layout explicitly, not just round-trip
     * equality: a host that silently used native (little-endian) byte
     * order would still pass the round-trip check above. */
    CHECK(memory.chip[8] == 0x11 && memory.chip[9] == 0x22 /* ADR-0016: chip window */
              && memory.chip[10] == 0x33 && memory.chip[11] == 0x44,
          "bytes are stored big-endian (most significant byte first)");
}

static void test_memory_read_write_accept_every_address_on_the_map(void)
{
    /* R0355 (ADR-0016): the interim range check is RETIRED - the
     * historical map accepts every address. This test used to assert
     * the rejection at 1021 (INTERIM_SIZE - 3); that span is ordinary
     * chip RAM now, and the map's conventions have their own suite
     * (test_memory_map.c). */
    am_memory_t memory = {0};
    uint32_t value = 0;

    printf("test_memory_read_write_accept_every_address_on_the_map\n");
    am_memory_init(&memory);

    CHECK(am_memory_write32(&memory, 1021u, 0xCAFEBABEu) == AM_OK,
          "write32 across the old interim edge (1021) is ordinary chip RAM (ADR-0016)");
    CHECK(am_memory_read32(&memory, 1021u, &value) == AM_OK && value == 0xCAFEBABEu,
          "read32 across the old interim edge round-trips");
    /* R0565 ADR-0016 A1 (CC-46): amended where it lives - $080000 is chip RAM now (the repeat; it read 0 here only because chip[0] is 0),
     * so the unmapped-gap probe moves to $C80000. Was: $080000. */
    CHECK(am_memory_read32(&memory, 0x00C80000u, &value) == AM_OK && value == 0u,
          "read32 in the unmapped gap follows the convention: $00000000, AM_OK (H-M1)");
}

static void test_machine_reset_cascades_cpu_reset_correctly(void)
{
    am_machine_t m = {0};
    unsigned char vector_image[8];

    printf("test_machine_reset_cascades_cpu_reset_correctly\n");
    am_machine_init(&m);

    /* R0357 (ADR-0016 U4/C3): the composed reset fetches its vectors
     * through the ROM OVERLAY, so the pair moves into a synthetic
     * image (TEST_PC's odd value is deliberate and safe here: reset
     * STORES pc, and this test never executes from it - the bit-
     * faithful transfer is what is under test). */
    vector_image[0] = (unsigned char)(TEST_SSP >> 24);
    vector_image[1] = (unsigned char)((TEST_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((TEST_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(TEST_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(TEST_PC >> 24);
    vector_image[5] = (unsigned char)((TEST_PC >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((TEST_PC >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(TEST_PC & 0xFFu);
    CHECK(am_memory_load_rom(&m.memory, vector_image, 8u) == AM_OK,
          "the synthetic vector image loads");

    CHECK(am_machine_reset(&m) == AM_OK, "am_machine_reset returns AM_OK");
    CHECK(m.memory.overlay == 1,
          "the reset asserted the ROM overlay - power-on is a reset (ADR-0016 D4)");
    CHECK(m.cpu.ssp == TEST_SSP,
          "machine.cpu.ssp reflects the ROM image after am_machine_reset (R0357)");
    CHECK(m.cpu.pc == TEST_PC,
          "machine.cpu.pc reflects the ROM image after am_machine_reset (R0357)");
    CHECK(m.cpu.sr == 0x2700u,
          "machine.cpu.sr is 0x2700 after am_machine_reset");
}

static void test_reset_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_reset_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    seed_reset_vector(&memory_a);
    seed_reset_vector(&memory_b);

    am_cpu_reset(&cpu_a, &memory_a);
    am_cpu_reset(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently reset cpus with identical memory are byte-for-byte identical");
}

static void test_dump_state(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    char buffer[512];
    char tiny_buffer[4];

    printf("test_dump_state\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    seed_reset_vector(&memory);
    am_cpu_reset(&cpu, &memory);

    CHECK(am_cpu_dump_state(&cpu, buffer, sizeof(buffer)) == AM_OK,
          "dump_state returns AM_OK for a large-enough buffer");
    CHECK(strstr(buffer, "SSP=00123456") != NULL,
          "dump_state output contains the correct SSP value");
    CHECK(strstr(buffer, "PC=00ABCDEF") != NULL,
          "dump_state output contains the correct PC value");
    CHECK(strstr(buffer, "SR=2700") != NULL,
          "dump_state output contains the correct SR value");
    CHECK(am_cpu_dump_state(&cpu, tiny_buffer, sizeof(tiny_buffer))
              == AM_ERROR_INVALID_ARGUMENT,
          "dump_state rejects an undersized buffer instead of truncating");
}

int main(void)
{
    printf("=== Aminds R0003 CPU Reset Sequence verification ===\n\n");

    test_reset_reads_ssp_and_pc_from_memory();
    test_reset_sets_supervisor_mode_and_masks_interrupts();
    test_reset_does_not_touch_data_and_address_registers();
    test_reset_is_idempotent();
    test_reset_rejects_null_cpu();
    test_reset_rejects_null_memory();
    test_reset_rejects_uninitialized_cpu();
    test_reset_rejects_uninitialized_memory();
    test_memory_read_write_roundtrip();
    test_memory_read_write_accept_every_address_on_the_map();
    test_machine_reset_cascades_cpu_reset_correctly();
    test_reset_is_deterministic_across_instances();
    test_dump_state();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
