/*
 * am_diagrom_run.c
 *
 * R0417 (ADR-0032 Decision 8) - THE DiagROM INSTRUMENT'S DRIVER.
 *
 * Loads a ROM image through am_memory_load_rom, resets the machine,
 * runs it, samples the modelled TXD pin and decodes the bit stream back
 * into characters AT THE RATE THE MODEL'S OWN SERPER DEFINES. It is the
 * chipset's FIRST EXTERNAL ORACLE run: a ROM written by somebody who
 * never saw this project, executed against this machine.
 *
 * IT IS AN INSTRUMENT, NOT A GATE, and that is permanent (ADR-0032 D8,
 * specification S-6). It is NOT part of `cmake --build build --target
 * verify` and must never become part of it: the image is FETCHED, NEVER
 * COMMITTED (tools/fetch_diagrom.sh - the conservative licence reading
 * and the SingleStepTests precedent), so a gate depending on it would
 * fail on a clean checkout. Its findings are REPORTED, never
 * auto-corrected, and any apparent DiagROM-side defect is FRANCESCO'S
 * to report to its author personally - never an AI-drafted message
 * (R0415's own recommendation, adopted).
 *
 * THE ONE HONEST LIMITATION, stated here rather than left to be found.
 * ADR-0032 D5's polling contract is per COLOUR CLOCK, after the tick.
 * A driver that also has to EXECUTE GUEST CODE cannot poll that finely:
 * am_machine_step is atomic per instruction, so this driver samples the
 * pin at INSTRUCTION BOUNDARIES and records the machine clock with each
 * sample. That is sufficient and it is checked rather than assumed -
 * the driver reports the LARGEST gap between two consecutive samples,
 * and a gap smaller than one bit interval means no bit could have been
 * missed. The per-colour-clock contract itself is asserted where it
 * belongs, in tests/machine/test_serial_uart.c, which drives the clock
 * directly and executes no guest code.
 *
 * Usage: am_diagrom_run <rom-image> [frames]
 *   frames defaults to 10 PAL frames.
 * Exit status: 0 decoded (possibly nothing), 1 usage/IO error,
 *   2 the image cannot be loaded onto the ratified memory map - which
 *     is a finding about the map and the image, not a failure of the
 *     run, and is printed in full.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_IMAGE   (1024u * 1024u)
#define MAX_EDGES   200000u

static unsigned char g_image[MAX_IMAGE];
static am_machine_t  g_machine;

/* The pin timeline, TRANSITIONS ONLY: a level that does not change
 * carries no information, and a serial line spends most of its time
 * idle at MARK. */
typedef struct {
    uint64_t cck;
    uint8_t  level;
    uint16_t serper;
} edge_t;

static edge_t g_edges[MAX_EDGES];
static unsigned g_nedges = 0u;

static void record(uint64_t cck, uint8_t level, uint16_t serper)
{
    if (g_nedges >= MAX_EDGES) {
        return;
    }
    if (g_nedges > 0u
            && g_edges[g_nedges - 1u].level == level
            && g_edges[g_nedges - 1u].serper == serper) {
        return;
    }
    g_edges[g_nedges].cck = cck;
    g_edges[g_nedges].level = level;
    g_edges[g_nedges].serper = serper;
    g_nedges++;
}

static uint8_t level_at(uint64_t cck)
{
    unsigned i;
    uint8_t level = 1u;         /* before the first sample: MARK */

    for (i = 0u; i < g_nedges; i++) {
        if (g_edges[i].cck > cck) {
            break;
        }
        level = g_edges[i].level;
    }
    return level;
}

int main(int argc, char **argv)
{
    FILE *f;
    size_t size;
    uint32_t frames = 10u;
    uint32_t ssp;
    uint32_t pc;
    uint64_t last_cck = 0u;
    uint64_t max_gap = 0u;
    uint64_t limit;
    unsigned i;
    unsigned decoded = 0u;
    unsigned char text[4096];
    unsigned ntext = 0u;

    if (argc < 2) {
        fprintf(stderr, "usage: %s <rom-image> [frames]\n", argv[0]);
        return 1;
    }
    if (argc > 2) {
        frames = (uint32_t)strtoul(argv[2], NULL, 10);
        if (frames == 0u) {
            frames = 1u;
        }
    }
    f = fopen(argv[1], "rb");
    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        fprintf(stderr, "  fetch the official binary first: tools/fetch_diagrom.sh\n");
        return 1;
    }
    size = fread(g_image, 1u, MAX_IMAGE, f);
    (void)fclose(f);

    printf("=== R0417 DiagROM instrument (ADR-0032 D8) ===\n");
    printf("image        : %s\n", argv[1]);
    printf("image size   : %lu bytes\n", (unsigned long)size);
    if (size >= 8u) {
        ssp = ((uint32_t)g_image[0] << 24) | ((uint32_t)g_image[1] << 16)
            | ((uint32_t)g_image[2] << 8) | (uint32_t)g_image[3];
        pc  = ((uint32_t)g_image[4] << 24) | ((uint32_t)g_image[5] << 16)
            | ((uint32_t)g_image[6] << 8) | (uint32_t)g_image[7];
        printf("longword 0   : $%08lX", (unsigned long)ssp);
        /*
         * The 68000 reads longword 0 as the RESET SSP. Some diagnostic
         * ROMs put an identifying magic there instead and set up their
         * own stack (or, in DiagROM's case, use none at all - its own
         * header says "NO ram can be used. meaning NO variables. NO
         * stack"). Printing the ASCII when it is printable keeps this
         * line from reading as a nonsense stack pointer.
         */
        if ((g_image[0] >= 0x20u && g_image[0] < 0x7Fu)
                && (g_image[1] >= 0x20u && g_image[1] < 0x7Fu)
                && (g_image[2] >= 0x20u && g_image[2] < 0x7Fu)
                && (g_image[3] >= 0x20u && g_image[3] < 0x7Fu)) {
            printf("  (the 68000 reads this as the reset SSP; here it is the"
                   " ASCII magic \"%c%c%c%c\")",
                   g_image[0], g_image[1], g_image[2], g_image[3]);
        } else {
            printf("  (the reset SSP)");
        }
        printf("\n");
        printf("longword 1   : $%08lX  (the reset PC)\n", (unsigned long)pc);
    } else {
        ssp = 0u;
        pc = 0u;
    }
    printf("model ROM win: $%06lX, %lu bytes (ADR-0016's ratified map)\n",
           (unsigned long)AM_MEMORY_ROM_BASE, (unsigned long)AM_MEMORY_ROM_SIZE);

    /*
     * THE MAP CHECK, BEFORE ANY LOAD - and it refuses rather than
     * adapting. am_memory_load_rom rejects an oversized image outright
     * ("size > AM_MEMORY_ROM_SIZE is REJECTED, never truncated -
     * ADR-0016 C7: a truncated ROM is a fabricated ROM"), and this
     * driver will not do behind the accessor's back what the accessor
     * refuses to do in front of it. An image built for a different ROM
     * base is likewise refused rather than relocated: its own absolute
     * addresses would then point nowhere, and a run that produced
     * output from that would be producing fiction.
     */
    if (size == 0u || size > (size_t)AM_MEMORY_ROM_SIZE) {
        printf("\nNOT RUN - the image does not fit this machine's ROM window.\n");
        printf("  This is a FINDING ABOUT THE MAP AND THE IMAGE, not a model\n");
        printf("  defect and not something this driver may work around:\n");
        printf("    - the image is %lu bytes; the window is %lu bytes\n",
               (unsigned long)size, (unsigned long)AM_MEMORY_ROM_SIZE);
        printf("    - am_memory_load_rom REJECTS an oversized image rather\n");
        printf("      than truncating it (ADR-0016 C7), and truncating it\n");
        printf("      here would be the same fabrication one call deeper\n");
        printf("    - the reset PC above says which base the image was\n");
        printf("      built for; this machine's ROM lives at $%06lX\n",
               (unsigned long)AM_MEMORY_ROM_BASE);
        printf("  Resolving it is an ADR-0016 question (the ratified memory\n");
        printf("  map, and the Kickstart 1.3 / 256 KB reference machine) and\n");
        printf("  therefore Francesco's, not this instrument's.\n");
        return 2;
    }
    if (pc >= (uint32_t)AM_MEMORY_ROM_BASE
            && pc < (uint32_t)(AM_MEMORY_ROM_BASE + AM_MEMORY_ROM_SIZE)) {
        printf("reset PC is inside this machine's ROM window - good.\n");
    } else if (pc < 0x00040000u) {
        printf("reset PC is inside the overlay window - good.\n");
    } else {
        printf("\nNOT RUN - the image's reset PC $%08lX lies outside both this\n",
               (unsigned long)pc);
        printf("  machine's ROM window and the reset overlay, so the image was\n");
        printf("  built for a different ROM base. Relocating it would make its\n");
        printf("  own absolute addresses point nowhere; refused rather than\n");
        printf("  improvised. An ADR-0016 question, and Francesco's.\n");
        return 2;
    }

    memset(&g_machine, 0, sizeof(g_machine));
    if (am_machine_init(&g_machine) != AM_OK) {
        fprintf(stderr, "machine init failed\n");
        return 1;
    }
    if (am_memory_load_rom(&g_machine.memory, g_image, (uint32_t)size) != AM_OK) {
        fprintf(stderr, "am_memory_load_rom refused the image\n");
        return 2;
    }
    if (am_machine_reset(&g_machine) != AM_OK) {
        fprintf(stderr, "machine reset failed\n");
        return 1;
    }

    limit = (uint64_t)frames * (uint64_t)AM_TIMING_CCK_PER_FRAME_PAL;
    printf("running      : %lu PAL frame(s) = %lu colour clocks\n",
           (unsigned long)frames, (unsigned long)limit);
    printf("\n");

    record(g_machine.timing.cck, (uint8_t)am_chipset_serial_tx(&g_machine.chipset),
           g_machine.chipset.ser_per);
    while (g_machine.timing.cck < limit) {
        uint64_t before = g_machine.timing.cck;

        if (am_machine_step(&g_machine) != AM_OK) {
            printf("(the machine stopped stepping at cck %lu)\n",
                   (unsigned long)before);
            break;
        }
        if (g_machine.timing.cck - before > max_gap) {
            max_gap = g_machine.timing.cck - before;
        }
        last_cck = g_machine.timing.cck;
        record(last_cck, (uint8_t)am_chipset_serial_tx(&g_machine.chipset),
               g_machine.chipset.ser_per);
    }

    printf("SERPER in force at the end: $%04X (RATE %u -> %u CCK per bit)\n",
           (unsigned)g_machine.chipset.ser_per,
           (unsigned)(g_machine.chipset.ser_per & AM_CHIPSET_SERPER_RATE),
           (unsigned)((g_machine.chipset.ser_per & AM_CHIPSET_SERPER_RATE) + 1u));
    printf("pin transitions recorded  : %u\n", g_nedges);
    printf("largest sampling gap      : %lu CCK\n", (unsigned long)max_gap);

    /*
     * THE DECODE, tools-side by Manifest Sec 14.2 and at the MODELLED
     * rate by ADR-0032 D5: the interval comes out of the machine's own
     * SERPER, never out of an assumed constant. The sampling phase is
     * CC-28's, the same convention the model itself uses - the start
     * bit's span plus half a bit, then one interval per bit.
     */
    for (i = 1u; i < g_nedges && ntext < sizeof(text); i++) {
        uint16_t serper;
        uint32_t interval;
        uint64_t edge;
        uint64_t sample;
        unsigned bit;
        unsigned value = 0u;

        if (!(g_edges[i - 1u].level == 1u && g_edges[i].level == 0u)) {
            continue;           /* not a start edge */
        }
        edge = g_edges[i].cck;
        serper = g_edges[i].serper;
        interval = (uint32_t)(serper & AM_CHIPSET_SERPER_RATE) + 1u;
        if ((serper & AM_CHIPSET_SERPER_LONG) != 0u) {
            continue;           /* 9-bit receive is the RX side's mode */
        }
        if (max_gap >= interval) {
            printf("REFUSING TO DECODE: the largest sampling gap (%lu CCK) is not\n",
                   (unsigned long)max_gap);
            printf("  smaller than one bit interval (%lu CCK), so a bit could have\n",
                   (unsigned long)interval);
            printf("  been missed and any decode would be a guess.\n");
            break;
        }
        for (bit = 0u; bit < 8u; bit++) {
            sample = edge + (uint64_t)((3u * interval) / 2u)
                   + (uint64_t)bit * (uint64_t)interval;
            if (level_at(sample) != 0u) {
                value |= (1u << bit);
            }
        }
        /*
         * Skip past this character so its own data bits are not mistaken
         * for start edges - and skip only as far as 9.5 BIT TIMES, not
         * ten.
         *
         * THE HALF-BIT MARGIN IS LOAD-BEARING and was found the hard way
         * (recorded rather than quietly fixed): a driver that also
         * executes guest code samples the pin at instruction boundaries,
         * so a recorded transition sits up to `max_gap` colour clocks
         * LATE. With a full-ten-bit skip and back-to-back characters -
         * which is exactly what a TBE-polling sender produces, because
         * the buffer empties the moment the word moves to the shifter -
         * a start edge recorded early against a previous edge recorded
         * late falls INSIDE the skip window and is swallowed, and the
         * decode runs off into the middle of the next character. The
         * first four characters of a test stream decoded correctly and
         * everything after them was noise.
         *
         * At 9.5 bit times the window ends in the middle of the stop
         * bit: after the last possible in-character transition (the stop
         * bit's own leading edge, at nine bit times) and before the next
         * character's start bit (at ten). It is correct for any jitter
         * below half a bit interval, and `max_gap` is reported above so
         * that condition can be checked rather than assumed.
         *
         * The decoder assumes 8N1 - eight data bits, one stop bit, ten
         * bit times per character - which is what DiagROM emits (its own
         * README: "output will also be done on serialport at 9600BPS
         * 8N1"). A word with two stop bits would need eleven, and the
         * model happily transmits one; the instrument does not guess.
         */
        while (i + 1u < g_nedges
               && g_edges[i + 1u].cck < edge + (uint64_t)((19u * interval) / 2u)) {
            i++;
        }
        text[ntext++] = (unsigned char)value;
        decoded++;
    }

    printf("characters decoded        : %u\n\n", decoded);
    if (decoded > 0u) {
        printf("--- decoded serial output (text) ---\n");
        for (i = 0u; i < ntext; i++) {
            putchar((text[i] >= 0x20u && text[i] < 0x7Fu)
                    ? (int)text[i]
                    : ((text[i] == 0x0Au || text[i] == 0x0Du) ? (int)text[i] : '.'));
        }
        printf("\n--- decoded serial output (hex) ---\n");
        for (i = 0u; i < ntext; i++) {
            printf("%02X%s", (unsigned)text[i], ((i % 16u) == 15u) ? "\n" : " ");
        }
        printf("\n");
    } else {
        printf("(no characters on TXD in this run - reported, not explained away)\n");
    }
    return 0;
}
