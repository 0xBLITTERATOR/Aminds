/*
 * am68k_timed_check.c - R0362's acceptance harness for the timed guest.
 *
 * Runs rulez.bin inside am_machine_t and checks what a timed test must
 * check and a golden-output comparison cannot: not only THAT the right
 * lines appear, but WHEN they appear on the machine's own clock.
 *
 * Like R0359's runner this is a validation tool living outside the
 * machine model (Manifest Sec 15.7): it services the TRAP #15 hostcall
 * by watching for the handler stub, and reads `timing.cck` to observe.
 * It adds nothing to the model and the guest cannot tell it is there.
 *
 * Checks, all fatal:
 *   1. exactly 20 lines, each exactly "Amind Rulez!!\n";
 *   2. every line-to-line interval within TOLERANCE_CCK of two seconds
 *      of PAL colour clocks;
 *   3. the guest halts through STOP rather than running out of steps.
 * It also reports the measured ratio between modelled Amiga time and
 * host wall-clock time. That number is printed, never asserted - and
 * it is ALWAYS printed together with the build configuration that
 * produced it, because it is meaningless without one: an unoptimised
 * build of this model runs about five times slower than an optimised
 * one, so quoting the ratio bare invites a conclusion about the
 * machine that is really a fact about the compiler flags (R0363).
 */
/* clock_gettime is POSIX, and this project compiles to a strict C
 * standard; the wall-clock reading is reported, never asserted. */
#define _POSIX_C_SOURCE 199309L

#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_cpu.h"
#include "aminds/am_timing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define HOSTSTUB_ADDRESS 0x00000FFCu
#define BOOT_SSP         0x00078000u
#define LOAD_ADDRESS     0x00000FFCu
#define ENTRY_ADDRESS    0x00001000u
#define STEP_CAP         400000000ull

/*
 * The build configuration, detected rather than assumed: __OPTIMIZE__
 * is defined by GCC and Clang at -O1 and above, NDEBUG by CMake's
 * Release and RelWithDebInfo configurations. A performance number
 * quoted without this is a number about the compiler, not the model.
 */
#if defined(__OPTIMIZE__)
#define IS_OPTIMISED_BUILD 1
#if defined(NDEBUG)
#define BUILD_CONFIGURATION "optimised, NDEBUG"
#else
#define BUILD_CONFIGURATION "optimised"
#endif
#else
#define IS_OPTIMISED_BUILD 0
#define BUILD_CONFIGURATION "UNOPTIMISED (-O0, the CMake Debug default)"
#endif

#define EXPECTED_LINES   20
#define EXPECTED_TEXT    "Amind Rulez!!\n"
/* Two seconds of PAL colour clocks - the machine's own definition. */
#define TARGET_CCK       (2ull * (unsigned long long)AM_TIMING_CCK_HZ_PAL)
/* One part in ten thousand: far wider than the measured 1-4 CCK error,
 * narrow enough that a broken delay could not pass. */
#define TOLERANCE_CCK    (TARGET_CCK / 10000ull)

static am_machine_t g_machine;
static char g_line[256];

int main(int argc, char **argv)
{
    am_machine_t *m = &g_machine;
    unsigned char vector_image[8];
    FILE *f;
    uint32_t address = LOAD_ADDRESS;
    unsigned long long steps = 0;
    uint64_t previous_cck = 0;
    struct timespec t0;
    struct timespec t1;
    double wall;
    int byte;
    int lines = 0;
    int line_len = 0;
    int failures = 0;

    const char *expected_text = EXPECTED_TEXT;

    /* research/RealTime_Fidelity_Recovery: an optional second argument
     * overrides the expected per-line text, so the busy-machine guest
     * (busy.c, "Amind Busy!!") reuses this harness unchanged. With one
     * argument the behaviour is exactly R0362's. */
    if (argc == 3) {
        expected_text = argv[2];
    } else if (argc != 2) {
        fprintf(stderr, "usage: %s <guest.bin> [expected-line-text]\n", argv[0]);
        return 4;
    }
    if (am_machine_init(m) != AM_OK) {
        fprintf(stderr, "am_machine_init failed\n");
        return 4;
    }

    f = fopen(argv[1], "rb");
    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 4;
    }
    while ((byte = fgetc(f)) != EOF) {
        if (am_memory_storage_write8(&m->memory, address++, (uint8_t)byte) != AM_OK) {
            fprintf(stderr, "load failed at 0x%06X\n", (unsigned)address);
            fclose(f);
            return 4;
        }
    }
    fclose(f);

    /* The historical boot (R0357), exactly as R0359's runner performs it. */
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(ENTRY_ADDRESS >> 24);
    vector_image[5] = (unsigned char)((ENTRY_ADDRESS >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((ENTRY_ADDRESS >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(ENTRY_ADDRESS & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        fprintf(stderr, "historical boot failed\n");
        return 4;
    }

    printf("R0362: two seconds of Amiga time is %llu colour clocks "
           "(tolerance +/- %llu)\n",
           TARGET_CCK, TOLERANCE_CCK);
    clock_gettime(CLOCK_MONOTONIC, &t0);

    while (!m->cpu.stopped) {
        if (steps++ >= STEP_CAP) {
            fprintf(stderr, "[FAIL] step cap hit at pc=0x%06X\n", (unsigned)m->cpu.pc);
            return 3;
        }
        if (am_machine_step(m) != AM_OK) {
            fprintf(stderr, "[FAIL] step %llu failed at pc=0x%06X\n",
                    steps, (unsigned)m->cpu.pc);
            return 2;
        }
        if (m->cpu.pc == HOSTSTUB_ADDRESS) {
            char c = (char)(m->cpu.d[0] & 0xFFu);

            if (line_len < (int)sizeof(g_line) - 1) {
                g_line[line_len++] = c;
            }
            if (c == '\n') {
                unsigned long long delta;

                g_line[line_len] = '\0';
                lines++;
                {   /* newline-tolerant compare: the override arg cannot
                     * carry a literal '\n', so match the text before it. */
                    size_t gl = strlen(g_line);
                    size_t el = strlen(expected_text);
                    if (gl > 0u && g_line[gl - 1u] == '\n') { gl--; }
                    if (el > 0u && expected_text[el - 1u] == '\n') { el--; }
                    if (gl != el || strncmp(g_line, expected_text, gl) != 0) {
                        printf("  [FAIL] line %d text is \"%s\"\n", lines, g_line);
                        failures++;
                    }
                }
                if (lines == 1) {
                    printf("  line %2d at cck %10llu (first line: no interval yet)\n",
                           lines, (unsigned long long)m->timing.cck);
                } else {
                    delta = (unsigned long long)(m->timing.cck - previous_cck);
                    if (delta > TARGET_CCK + TOLERANCE_CCK
                            || delta + TOLERANCE_CCK < TARGET_CCK) {
                        printf("  [FAIL] line %2d interval %llu cck, expected %llu\n",
                               lines, delta, TARGET_CCK);
                        failures++;
                    } else {
                        printf("  line %2d at cck %10llu  interval %llu cck  "
                               "(%+lld from two seconds)\n",
                               lines, (unsigned long long)m->timing.cck, delta,
                               (long long)delta - (long long)TARGET_CCK);
                    }
                }
                previous_cck = m->timing.cck;
                line_len = 0;
            }
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    wall = (double)(t1.tv_sec - t0.tv_sec)
         + (double)(t1.tv_nsec - t0.tv_nsec) / 1e9;

    if (lines != EXPECTED_LINES) {
        printf("  [FAIL] %d lines printed, expected %d\n", lines, EXPECTED_LINES);
        failures++;
    }

    printf("\n%d lines, %llu steps, %llu colour clocks = %.3f s of Amiga time\n",
           lines, steps, (unsigned long long)m->timing.cck,
           (double)m->timing.cck / (double)AM_TIMING_CCK_HZ_PAL);
    printf("host wall clock %.3f s -> this machine runs at %.3fx real "
           "Amiga speed on this host, built %s\n",
           wall, ((double)m->timing.cck / (double)AM_TIMING_CCK_HZ_PAL) / wall,
           BUILD_CONFIGURATION);
    if (!IS_OPTIMISED_BUILD) {
        printf("NOTE: this is an UNOPTIMISED build. The ratio above is a fact "
               "about the compiler flags, not about the machine model - "
               "configure with -DCMAKE_BUILD_TYPE=Release for a figure that "
               "means something about Aminds.\n");
    }

    if (failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", failures);
    return 1;
}
