/*
 * am_kickstart_rom.c - R0592 (ADR-0097 D4, D6; spec KS-3, KS-8.5): the known list and the refusal messages. See the header.
 */
#include "am_kickstart_rom.h"

typedef struct {
    const char *name;
    const char *evidence;
    uint32_t size;
    uint8_t sha256[32];
} am_ksrom_known_t;

/* The list (KS-3.1). Today ONE entry: the digest is the pinned one the repository has always carried (the former src/hal/rpi4/CMakeLists.txt
 * configure-time check), a digest and not ROM bytes. An entry is added only by a later release (KS-3.4), with a non-empty `evidence`. */
static const am_ksrom_known_t am_ksrom_known[] = {
    { "Kickstart 1.3 rev 34.5 A500", "R0449; every Oracle run and board sitting since", 262144u,
      { 0xEE, 0x05, 0x86, 0x2D, 0x81, 0x02, 0xA0, 0x84, 0x36, 0xAC, 0x40, 0x56, 0xDA, 0x7D, 0x54, 0x9D,
            0xB3, 0x16, 0x25, 0xC7, 0xD4, 0x7B, 0x24, 0xDF, 0xB7, 0xB3, 0xC9, 0xA5, 0xC1, 0x13, 0xCA, 0x53 } },
};

#define KNOWN_COUNT ((unsigned)(sizeof am_ksrom_known / sizeof am_ksrom_known[0]))
_Static_assert(KNOWN_COUNT <= AM_KSROM_MAX_ENTRIES, "the UNKNOWN message must fit the screen (KS-8.5, AT-5)");

unsigned am_ksrom_count(void) { return KNOWN_COUNT; }
const char *am_ksrom_name(unsigned i) { return i < KNOWN_COUNT ? am_ksrom_known[i].name : (const char *)0; }
const char *am_ksrom_evidence(unsigned i) { return i < KNOWN_COUNT ? am_ksrom_known[i].evidence : (const char *)0; }
uint32_t am_ksrom_entry_size(unsigned i) { return i < KNOWN_COUNT ? am_ksrom_known[i].size : 0u; }
const uint8_t *am_ksrom_entry_digest(unsigned i) { return i < KNOWN_COUNT ? am_ksrom_known[i].sha256 : (const uint8_t *)0; }

int am_ksrom_check(uint32_t size, const uint8_t digest[32], unsigned *index)
{
    unsigned i;
    unsigned k;
    int size_known = 0;

    for (i = 0u; i < KNOWN_COUNT; i++) {
        if (am_ksrom_known[i].size != size) {
            continue;
        }
        size_known = 1;
        for (k = 0u; k < 32u && am_ksrom_known[i].sha256[k] == digest[k]; k++) {
        }
        if (k == 32u) {
            if (index != (unsigned *)0) {
                *index = i;
            }
            return AM_KSROM_OK;
        }
    }
    return size_known ? AM_KSROM_UNKNOWN : AM_KSROM_BADSIZE;
}

void am_ksrom_hex(const uint8_t digest[32], char out[65])
{
    static const char hexd[] = "0123456789abcdef";
    unsigned i;

    for (i = 0u; i < 32u; i++) {
        out[2u * i] = hexd[digest[i] >> 4];
        out[2u * i + 1u] = hexd[digest[i] & 15u];
    }
    out[64] = '\0';
}

/* ---- the messages (KS-8.5, English; each line at most 38 characters) ---- */

static unsigned put(char lines[][AM_KSROM_LINE_MAX], unsigned n, const char *text)
{
    unsigned i = 0u;

    while (text[i] != '\0' && i < AM_KSROM_TEXT_MAX) {
        lines[n][i] = text[i];
        i++;
    }
    lines[n][i] = '\0';
    return n + 1u;
}

static void put_decimal(char *out, uint32_t v)
{
    char tmp[11];
    unsigned n = 0u;
    unsigned i;

    do {
        tmp[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u);
    for (i = 0u; i < n; i++) {
        out[i] = tmp[n - 1u - i];
    }
    out[n] = '\0';
}

static const char k_again[] = "Switch off and on to try again.";

unsigned am_ksrom_message(unsigned kind, uint32_t n, char lines[][AM_KSROM_LINE_MAX])
{
    unsigned c = 0u;
    unsigned i;
    char buf[AM_KSROM_LINE_MAX];

    switch (kind) {
    case AM_KSROM_MSG_CARD:
        c = put(lines, c, "Cannot read the SD card");
        c = put(lines, c, "The card is missing, not FAT32,");
        c = put(lines, c, "or does not answer.");
        c = put(lines, c, k_again);
        break;
    case AM_KSROM_MSG_ABSENT:
        c = put(lines, c, "Kickstart ROM not found");
        c = put(lines, c, "Put the file Kickstart_A500.ROM");
        c = put(lines, c, "in the folder /aminds/ROM on the");
        c = put(lines, c, "SD card, then switch off and on.");
        break;
    case AM_KSROM_MSG_SIZE: {
        const char *pre = "This one is ";
        unsigned p = 0u;
        unsigned q = 0u;
        char num[12];

        c = put(lines, c, "Kickstart ROM has the wrong size");
        c = put(lines, c, "The file must be 262144 bytes.");
        put_decimal(num, n);
        while (pre[p] != '\0') {
            buf[p] = pre[p];
            p++;
        }
        while (num[q] != '\0') {
            buf[p++] = num[q++];
        }
        buf[p++] = ' ';
        buf[p++] = 'b';
        buf[p++] = 'y';
        buf[p++] = 't';
        buf[p++] = 'e';
        buf[p++] = 's';
        buf[p++] = '.';
        buf[p] = '\0';
        c = put(lines, c, buf);
        c = put(lines, c, k_again);
        break;
    }
    case AM_KSROM_MSG_UNKNOWN:
        c = put(lines, c, "Kickstart ROM not recognised");
        c = put(lines, c, "Aminds runs only these ROMs:");
        for (i = 0u; i < KNOWN_COUNT; i++) {
            unsigned p = 0u;
            const char *nm = am_ksrom_known[i].name;
            unsigned q = 0u;

            buf[p++] = ' ';
            buf[p++] = ' ';
            while (nm[q] != '\0' && p < AM_KSROM_TEXT_MAX) {
                buf[p++] = nm[q++];
            }
            buf[p] = '\0';
            c = put(lines, c, buf);
        }
        c = put(lines, c, k_again);
        break;
    case AM_KSROM_MSG_READ:
    default:
        c = put(lines, c, "Kickstart ROM could not be read");
        c = put(lines, c, "The card gave a read error.");
        c = put(lines, c, "Check the card and the file,");
        c = put(lines, c, "or copy the file again.");
        c = put(lines, c, k_again);
        break;
    }
    return c;
}
