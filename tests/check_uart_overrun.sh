#!/usr/bin/env bash
#
# check_uart_overrun.sh
#
# R0474 (specs/input_drain_cadence.md, criteria E1-E5) - THE DROPPED BYTE
# IS COUNTED, AND THE DRAIN RUNS AT THE TRAFFIC'S RATE.
#
# WHY A SOURCE-LEVEL GUARD. uart0.c and main.c compile in the CROSS target
# only, so no host test can execute either. This is the same instrument
# R0470 and R0471 used for the same reason.
#
# WHAT IT GUARDS AGAINST. Before this release the PL011's per-character
# error flags were read on every byte and masked away, so a lost byte left
# no trace but a packet the decoder could not validate - and a bad frame
# cannot tell an overrun from a bad cable. 229 bytes went that way in one
# sitting. Every clause below is a way that could silently come back.
#
#   (1) uart0_getc_nb reads DR ONCE into a variable, tests UART0_DR_OE,
#       and returns the low 8 bits of that same read. Two reads would be
#       two different characters.
#   (2) UART0_DR_OE is 1u << 11 and the datasheet sentence is quoted at
#       the define - a bare constant here is the magic Sec 7.2 forbids.
#   (3) ks_drain calls audio_drain_cb FIRST, then kbd_input_poll.
#   (4) exactly ONE run call passes ks_drain, and ks_field still polls -
#       the field-boundary drain is kept, being what runs when the guest
#       is not stepping.
#   (5) the status line prints uart_rx_overruns through the accessor.
#
# COMMENTS ARE STRIPPED BEFORE EVERY CODE CHECK, so this file's prose and
# the driver's own cannot satisfy a clause. Clause (2) deliberately reads
# the RAW file, because the quotation it checks for IS a comment.
# R0520 (ADR-0068 D4, D8, ratified 2026-10-03): reviewed where the
# assertions live and unchanged - the decode keeps running in ks_drain,
# ks_field and hal_wait_cb, because it touches no machine state; what changed
# is downstream of it (the bridge's sinks push to the input port instead of
# posting into the models, check_input_boundary.sh check (2)).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UART="${ROOT}/src/hal/rpi4/uart0.c"
MAIN="${ROOT}/src/hal/rpi4/main.c"
FAIL=0

echo "=== Checking the dropped byte is counted (R0474, E1-E5) ==="

for f in "${UART}" "${MAIN}"; do
    [ -f "$f" ] || { echo "  [FAIL] $f not found"; exit 1; }
done

strip() { sed -e 's://.*$::' "$1" | perl -0777 -pe 's{/\*.*?\*/}{}gs'; }
UC=$(strip "${UART}")
MC=$(strip "${MAIN}")
if [ -z "$(printf '%s' "${UC}${MC}" | tr -d '[:space:]')" ]; then
    echo "  [FAIL] the comment stripper produced nothing - refusing to pass on missing text"
    exit 1
fi

# --- (1) one read, the flag tested, the low byte returned --------------
BODY=$(printf '%s\n' "${UC}" | awk '/^int uart0_getc_nb\(void\)/,/^}/')
NREAD=$(printf '%s\n' "${BODY}" | grep -c 'MMIO32(UART0_DR)' || true)
if [ "${NREAD}" -ne 1 ]; then
    echo "  [FAIL] uart0_getc_nb reads UART0_DR ${NREAD} time(s), want exactly 1 - the flags and the character arrive together, and a second read is a second character"
    FAIL=1
elif printf '%s\n' "${BODY}" | grep -q 'UART0_DR_OE' \
  && printf '%s\n' "${BODY}" | grep -q '0xFFu'; then
    echo "  [PASS] uart0_getc_nb reads DR once, tests UART0_DR_OE and returns the low 8 bits"
else
    echo "  [FAIL] uart0_getc_nb does not test UART0_DR_OE, or no longer masks to the low byte - the overrun flag is being discarded again"
    FAIL=1
fi

if printf '%s\n' "${UC}" | grep -q 'g_uart0_rx_overruns++'; then
    echo "  [PASS] the overrun is counted where it is read"
else
    echo "  [FAIL] nothing increments g_uart0_rx_overruns - the flag is read and dropped"
    FAIL=1
fi

# --- (2) the define, and its source quoted (RAW file: it is a comment) --
if printf '%s\n' "${UC}" | grep -qE '#define[[:space:]]+UART0_DR_OE[[:space:]]+\(1u[[:space:]]*<<[[:space:]]*11\)'; then
    echo "  [PASS] UART0_DR_OE is (1u << 11)"
else
    echo "  [FAIL] UART0_DR_OE is missing or is not (1u << 11) - DR bit 11 is OE (BCM2711 Table 173)"
    FAIL=1
fi
if grep -q 'Overrun error' "${UART}" && grep -q 'Table 173' "${UART}"; then
    echo "  [PASS] the datasheet's own sentence is quoted at the define, with its table"
else
    echo "  [FAIL] UART0_DR_OE carries no quotation from BCM2711 Table 173 - a bare bit number here is the magic Sec 7.2 forbids"
    FAIL=1
fi

# --- (3) ks_drain's order ----------------------------------------------
KD=$(printf '%s\n' "${MC}" | awk '/^static void ks_drain\(void \*ctx\)/,/^}/')
L_AUD=$(printf '%s\n' "${KD}" | grep -n 'audio_drain_cb(ctx)' | head -1 | cut -d: -f1)
L_POLL=$(printf '%s\n' "${KD}" | grep -n 'kbd_input_poll()' | head -1 | cut -d: -f1)
if [ -n "${L_AUD}" ] && [ -n "${L_POLL}" ] && [ "${L_AUD}" -lt "${L_POLL}" ]; then
    echo "  [PASS] ks_drain: the audio producer first and complete, then the UART drain"
else
    echo "  [FAIL] ks_drain's order is wrong or incomplete (audio='${L_AUD}' poll='${L_POLL}') - the producer refills a DMA chain against a deadline; input work must not sit inside it"
    FAIL=1
fi

# --- (4) one run call passes ks_drain; ks_field still polls ------------
N_KSD=$(printf '%s\n' "${MC}" | grep -c 'ks_drain, &g_audio' || true)
if [ "${N_KSD}" -eq 1 ]; then
    echo "  [PASS] exactly one run call passes ks_drain"
else
    echo "  [FAIL] ${N_KSD} run call(s) pass ks_drain, want exactly 1"
    FAIL=1
fi
KF=$(printf '%s\n' "${MC}" | awk '/^static void ks_field\(void \*ctx\)/,/^}/')
if printf '%s\n' "${KF}" | grep -q 'kbd_input_poll()'; then
    echo "  [PASS] ks_field still drains at the field boundary - what runs when the guest is not stepping"
else
    echo "  [FAIL] ks_field no longer calls kbd_input_poll - the field drain is the one that runs between runs, and it is not redundant"
    FAIL=1
fi

# --- (5) the counter reaches the line Francesco reads ------------------
if printf '%s\n' "${MC}" | grep -q 'uart0_rx_overruns()' \
   && grep -q '" uart_rx_overruns="' "${MAIN}"; then
    echo "  [PASS] the status line prints uart_rx_overruns through the accessor"
else
    echo "  [FAIL] the status line does not print uart_rx_overruns - a counter no capture can show is the defect R0469 was opened to remove"
    FAIL=1
fi

# --- (6) every core wait drains the input, not only the audio ---------
#
# R0474's second cause: the 5 s status line is 305 characters on a polled
# UART - 26.5 ms of spinning - and 16.5 bytes arrive in that window at the
# firmware's 8 ms floor, against a 16-deep FIFO. One overrun per line,
# measured. The TX wait fed the audio and nothing drained the input. The
# same holds for every wait the HAL owns: R0466 exists for a write-back
# stop of 5.78 SECONDS.
HW=$(printf '%s\n' "${MC}" | awk '/^static void hal_wait_cb\(void \*ctx\)/,/^}/')
L_A=$(printf '%s\n' "${HW}" | grep -n 'audio_drain_cb(ctx)' | head -1 | cut -d: -f1)
L_P=$(printf '%s\n' "${HW}" | grep -n 'kbd_input_poll()' | head -1 | cut -d: -f1)
if [ -n "${L_A}" ] && [ -n "${L_P}" ] && [ "${L_A}" -lt "${L_P}" ]; then
    echo "  [PASS] hal_wait_cb feeds the audio first, then drains the input"
else
    echo "  [FAIL] hal_wait_cb is missing or its order is wrong (audio='${L_A}' poll='${L_P}') - every core wait must feed the PWM FIFO AND drain the UART"
    FAIL=1
fi
N_HOOK=$(printf '%s\n' "${MC}" | grep -c '_set_wait_hook(hal_wait_cb' || true)
N_OLD=$(printf '%s\n' "${MC}" | grep -c '_set_wait_hook(audio_drain_cb' || true)
if [ "${N_HOOK}" -eq 3 ] && [ "${N_OLD}" -eq 0 ]; then
    echo "  [PASS] all three wait hooks (framebuffer, UART, SD) bind hal_wait_cb"
else
    echo "  [FAIL] ${N_HOOK} wait hook(s) bind hal_wait_cb and ${N_OLD} still bind audio_drain_cb, want 3 and 0 - a wait that does not drain loses bytes for as long as it blocks"
    FAIL=1
fi

# --- (7) the positive counter reaches the line -------------------------
if printf '%s\n' "${MC}" | grep -q 'kb->packets' && grep -q '" kbd_packets="' "${MAIN}"; then
    echo "  [PASS] the status line prints kbd_packets - zero errors against zero traffic is no longer indistinguishable from zero errors against real traffic"
else
    echo "  [FAIL] the status line does not print kbd_packets - without it a clean run and a dead wire read the same, which is what cost R0470 three sittings"
    FAIL=1
fi

if [ "${FAIL}" -eq 0 ]; then
    echo "  [PASS] the dropped byte is counted, and the drain runs at the traffic's rate"
fi
exit "${FAIL}"
