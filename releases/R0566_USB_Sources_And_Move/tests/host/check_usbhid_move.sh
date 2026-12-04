#!/bin/sh
# check_usbhid_move.sh - R0566 (P1 of Native USB Input; ADR-0034 Amendment A2,
# RATIFIED by Francesco 2026-11-22, "a: ratifico (Recommended)").
#
# The standing check of ADR-0034 A2.3 (2): where the portable usbhid units
# live, what they include, who builds them. Spec:
# releases/R0566_USB_Sources_And_Move/specs/usbhid_move.md section 3.
#
#   M1  firmware/rp2040/src/ holds exactly main.c, firmware/rp2040/include/
#       exactly tusb_config.h; firmware/rp2040/tests/ does not exist
#   M2  src/hal/usbhid/ holds exactly the ten units and their ten headers;
#       tests/hal/usbhid/ exactly the four tests
#   M3  portable: every #include of src/hal/usbhid/*.{c,h} is parsed and names
#       a freestanding C header, aminds/am_packet.h or a header of the folder
#   M4  the RP2040 build names src/main.c and the ten units through
#       AMINDS_USBHID, and its three include directories
#   M5  HAL-only: nothing under src/machine/, include/, reference/ includes a
#       unit header or a usbhid path; in the root CMakeLists.txt src/hal/usbhid
#       appears only in the six unit-test targets' sources and includes
#   M6  no Pi image links a unit (until P4, which amends this row by name). R0573 (P4; spec usb_keyboard.md KB-12.6, ADR-0034 A2 / ADR-0093) AMENDS IT BY NAME:
#       with AMINDS_USB_KBD the image links exactly the six units of KB-3.10 (am_hid_report, am_kbd_state, am_packetizer, am_hid_mount, am_keymap, am_hostmap), named
#       in src/hal/rpi4/CMakeLists.txt only inside its if(AMINDS_USB_KBD) block, and the headers of those units are included only by usb_host.h (the four of the K range)
#       and usb_boot.c (am_keymap.h, am_hostmap.h) - nothing else of src/hal/usbhid/; outside that block, and for every other unit, M6 holds as written
#   M5  (R0573 amends it by name too, found at Gate 3: the release's host tests name the units): the root CMakeLists.txt also names src/hal/usbhid in R0573's eight host
#       test targets (test_usbk_encode, test_usbk_cells, test_usbk_cells_off, test_usbk_boot, test_usbk_wire, test_usbk_wire_off, test_usbk_preinit (Gate 3b, spec section 21 N-8, 2026-11-29), r0573_test_usbk_glue) and in the one
#       variable R0573_HID that lists the units they build
#   M6  (R0574 amends it by name again, MJ-11.6, a dated note of Gate 3, 2026-11-29): with AMINDS_USB_PTR the image links, in addition to R0573's six, exactly am_mouse_report and am_pad_report (core 3) and
#       am_hid_descriptor and am_pad_quirk (core 0), named in src/hal/rpi4/CMakeLists.txt only inside its if(AMINDS_USB_PTR) block; their headers are included by usb_host.h (am_mouse_report, am_pad_report,
#       am_hid_descriptor) and usb_boot.c (am_hid_descriptor, am_pad_quirk) and by no other file; without the option M6 holds as R0573 left it. M5 is amended by name too: R0574's ten host-test targets and the
#       two variables R0574_UNITS and R0574_GLUE_COMMON that list the units they build.
#   M6  (R0576 amends it by name again, spec usb_other_pads.md OP-3.7, ADR-0090 A5.2; RATIFIED by Francesco 2026-11-30; Gate 3, 2026-12-01): with AMINDS_USB_PAD the image links, from src/hal/usbhid/, the
#       units of R0574's list (am_hid_descriptor among them, now compiled with the K flags: OP-3.6) and, from src/hal/rpi4/, the Pi-only piece am_hid_select.c (NOT a unit: src/hal/usbhid/ still holds exactly
#       the ten, M2, M3 and M7 unchanged); the if(AMINDS_USB_PAD) block of src/hal/rpi4/CMakeLists.txt names exactly the unit am_hid_descriptor (its flags) and no usbhid path but ${AMINDS_ROOT}/src/hal/usbhid/;
#       am_hid_select.h's include of am_hid_descriptor.h and am_pad_report.h is the one further include of a unit header outside usb_host.h and usb_boot.c. Without the option M6 holds as R0574 left it.
#       M5 is amended by name too: R0576's nine host-test targets (the reader against the printer, r0576_test_pad_fmt, the ninth) and its two variables R0576_SEL_UNITS and R0576_GLUE.
#   [AMENDED BY NAME at R0577's Gate 3, 2026-12-02 (ADR-0090 Amendment A6, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; spec usb_default_switch.md DS-8.5): M5's host-test targets gain R0577's two
#       T-WIRE-H targets, r0577_test_wire_h (the wire path) and r0577_test_wire_h_uart (the UART path), which compile the Pico's portable units (R0573_HID, R0574_UNITS) and include src/hal/usbhid as R0574's and
#       R0576's host tests do. No variable is added. Nothing else of M5 changes.]
#   [AMENDED BY NAME at R0578's Gate 3, 2026-12-03 (ADR-0090 Amendment A7, ADR-0093 Amendment A3, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; spec usb_two_players.txt
#       revision 4, TP-3.8 (e)): M5's host-test targets gain R0578's two core-3 tests, r0578_test_tp_assign (T-ASSIGN) and r0578_test_tp_e2e (T-E2E), which compile the units through the variable
#       R0578_GLUE (R0576_GLUE's list, R0578's wrappers added) and include src/hal/usbhid as R0576's host tests do; the variable R0578_GLUE joins the list. Nothing else of M5 changes.]
#   M7  the freestanding syntax check compiles all ten units from the folder
#   P0  (not a spec row: Gate 3's guard) the include parser and the CMake
#       readers are run on known lines first, so that an awk that errors fails
#       the run instead of letting M3, M5 or M6 pass on empty output
#
# Usage: sh check_usbhid_move.sh [--root DIR]     (default: this repository)
#        sh check_usbhid_move.sh --selftest       (every mutant must fail it)
# POSIX sh (CMake may run it under /bin/sh). It reads files only; it compiles
# nothing. Text sweeps with /bin/grep -a (Gate 0 protocol A-iv-bis). Globs are
# expanded explicitly and an empty match is tolerated (Gate 2 note N2-4).
set -u
LC_ALL=C
export LC_ALL
GREP=/bin/grep

HERE=$(cd "$(dirname "$0")" && pwd)
SELF="$HERE/$(basename "$0")"
ROOT=$(cd "$HERE/../../../.." && pwd)
MODE=check
while [ $# -gt 0 ]; do
    case "$1" in
        --root) [ $# -ge 2 ] || { echo "  [FAIL] --root needs a directory"; exit 2; }
                ROOT=$2; shift 2 ;;
        --selftest) MODE=selftest; shift ;;
        *) echo "  [FAIL] unknown argument: $1"; exit 2 ;;
    esac
done

# The names, spelled once (spec 1.1). A release that adds a unit adds its name here.
UNITS="am_hid_descriptor am_hid_mount am_hid_report am_hostmap am_kbd_state am_keymap am_mouse_report am_packetizer am_pad_quirk am_pad_report"
TESTS="test_am_hid_mount.c test_am_hid_report.c test_am_keymap.c test_rp2040_firmware.c"
HOST_TARGETS="r0578_test_tp_assign r0578_test_tp_e2e r0577_test_wire_h r0577_test_wire_h_uart r0576_test_pad_fmt r0576_test_pad_sel r0576_pad_xcheck r0576_test_pad_glue r0576_test_ptr_ptt_r r0576_test_ptr_wire_r r0576_test_usbk_glue_r r0576_test_usbk_cells_r r0576_test_usbp_glue_r test_rp2040_firmware test_pad_quirk test_am_keymap test_am_hid_report test_am_hid_mount test_dm_firmware test_usbk_encode test_usbk_cells test_usbk_cells_off test_usbk_boot test_usbk_wire test_usbk_wire_off test_usbk_preinit r0573_test_usbk_glue test_ptr_padrep test_ptr_mouse test_ptr_ptt test_ptr_named test_ptr_wire test_ptr_cells r0574_test_usbp_glue r0574_test_usbp_tags r0574_test_usbk_glue_r r0574_test_usbk_cells_r test_ptr_fmt r0574_test_epreset"   # the last seven: R0573's, by name (M5); then the ten of R0574 and test_ptr_fmt, the eleventh (M5 amended by name, 2026-11-29 and 2026-11-30: the reader-against-printer test, I1; then r0574_test_epreset, the twelfth, N-4 2026-11-30: T-EPRESET, built like T-PTR from the usbhid units)
KBD_UNITS="am_hid_report am_hid_mount am_kbd_state am_packetizer am_keymap am_hostmap"   # R0573 KB-3.10: the six units an AMINDS_USB_KBD image links (M6)
PTR_UNITS="am_mouse_report am_pad_report am_hid_descriptor am_pad_quirk"
PAD_UNITS="am_hid_descriptor"   # R0576 OP-3.6, OP-3.7 (2026-12-01): the one unit the if(AMINDS_USB_PAD) block names (its K flags); the first nine names of HOST_TARGETS are R0576's (M5)   # R0574 MJ-3.8, MJ-11.6 (2026-11-29): the four units an AMINDS_USB_PTR image links in addition (M6): two on core 3, two on core 0
STD_HEADERS="stdint.h stdbool.h stddef.h string.h aminds/am_packet.h"

# A file's include lines: the "#include" lines, one per output line, as "file:line:text".
include_lines() {   # include_lines FILE...
    [ $# -gt 0 ] || return 0
    $GREP -aHn -E '^[[:space:]]*#[[:space:]]*include' "$@" 2>/dev/null
}
# Reads include_lines' output; prints "STATUS<TAB>NAME<TAB>file:line:text" per line, where
# NAME is what the line includes and STATUS is "parsed", or "unparsed" when the line
# is not <name> or "name" with at most a trailing comment (spec 3, M3: a macro or a
# computed name does not parse).
INCLUDE_AWK='
function parse(t,   s, od, cd, p, name, rest) {
    if (!match(t, /^[ \t]*#[ \t]*include[ \t]*/)) return ""
    s = substr(t, RLENGTH + 1)
    od = substr(s, 1, 1)
    if (od == "<") cd = ">"; else if (od == "\"") cd = "\""; else return ""
    s = substr(s, 2)
    p = index(s, cd); if (p <= 1) return ""
    name = substr(s, 1, p - 1)
    if (name ~ /[<>"]/) return ""
    rest = substr(s, p + 1); sub(/^[ \t]*/, "", rest)
    if (rest != "" && rest !~ /^\/[*\/]/) return ""
    return name
}
{
    line = $0; t = line
    sub(/^[^:]*:[0-9]+:/, "", t)
    name = parse(t)
    print (name == "" ? "unparsed" : "parsed") "\t" name "\t" line
}'
classify_includes() { awk "$INCLUDE_AWK"; }
is_unit_header() {   # is_unit_header BASENAME
    for u in $UNITS; do [ "$1" = "$u.h" ] && return 0; done
    return 1
}
# Lines that include a unit header (by basename) or a path with a usbhid component, among FILE...
foreign_includes() {   # foreign_includes FILE...
    include_lines "$@" | classify_includes | foreign_filter
}
foreign_filter() {   # reads classify_includes' output
    awk -F '\t' -v units="$UNITS" '
        BEGIN { n = split(units, u, " "); for (i = 1; i <= n; i++) h[u[i] ".h"] = 1 }
        $1 == "parsed" {
            k = split($2, c, "/"); bad = 0
            if (c[k] in h) bad = 1
            for (i = 1; i <= k; i++) if (c[i] == "usbhid") bad = 1
            if (bad) print $3
        }'
}
# The names in a directory (every entry, hidden ones too), sorted, space-separated.
listing() {   # listing DIR
    [ -d "$1" ] || { printf '%s' "<no directory>"; return 0; }
    ls -A "$1" | sort | tr '\n' ' ' | sed 's/ $//'
}
sorted_words() {   # sorted_words WORD...
    printf '%s\n' "$@" | sort | tr '\n' ' ' | sed 's/ $//'
}
# The arguments of the CMake command CMD whose first argument is TARGET, comments
# stripped (quote-aware), one per line; nothing if there is no such command.
cmake_args() {   # cmake_args FILE CMD TARGET
    awk -v want_cmd="$2" -v want_tgt="$3" '
    function flush() { if (tok != "") { args[++na] = tok; tok = "" } }
    BEGIN { depth = 0; inq = 0; pre = ""; found = 0 }
    {
        line = $0
        for (i = 1; i <= length(line); i++) {
            c = substr(line, i, 1)
            if (inq) { tok = tok c; if (c == "\\") { i++; tok = tok substr(line, i, 1) } else if (c == "\"") inq = 0; continue }
            if (c == "#") break
            if (c == "\"") { inq = 1; tok = tok c; continue }
            if (c == "(") {
                if (depth == 0) { cmd = pre; sub(/^.*[^A-Za-z0-9_]/, "", cmd); cmd = tolower(cmd); na = 0; tok = "" }
                else tok = tok c
                depth++; continue
            }
            if (c == ")") {
                depth--
                if (depth == 0) {
                    flush()
                    if (cmd == want_cmd && na >= 1 && args[1] == want_tgt && !found) {
                        for (k = 2; k <= na; k++) print args[k]
                        found = 1
                    }
                    pre = ""
                } else tok = tok c
                continue
            }
            if (depth == 0) { pre = pre c; continue }
            if (c == " " || c == "\t") flush(); else tok = tok c
        }
        if (depth == 0) pre = pre " "; else if (!inq) flush()
    }' "$1"
}
# Root CMakeLists.txt lines that name src/hal/usbhid, outside a comment, anywhere but
# inside an add_executable or target_include_directories command whose first argument
# is one of the six unit-test targets (the command tracked from its opening line to
# its balancing parenthesis; a mention inside a quoted argument counts too).
cmake_usbhid_outside() {   # cmake_usbhid_outside FILE
    awk -v okl="$HOST_TARGETS" '
    BEGIN { n = split(okl, a, " "); for (i = 1; i <= n; i++) ok[a[i]] = 1; depth = 0; inq = 0; pre = ""; a1 = ""; a1done = 0 }
    {
        line = $0; bad = 0
        for (i = 1; i <= length(line); i++) {
            c = substr(line, i, 1)
            if (substr(line, i, 14) == "src/hal/usbhid") {
                good = (depth >= 1 && a1done && (((cmd == "add_executable" || cmd == "target_include_directories") && (a1 in ok)) || (cmd == "set" && (a1 == "R0573_HID" || a1 == "R0574_UNITS" || a1 == "R0574_GLUE_COMMON" || a1 == "R0576_SEL_UNITS" || a1 == "R0576_GLUE" || a1 == "R0578_GLUE"))))
                if (!good) bad = 1
            }
            if (inq) { if (c == "\\") i++; else if (c == "\"") inq = 0; continue }
            if (c == "#") break
            if (c == "\"") { inq = 1; if (depth == 1 && !a1done) a1 = a1 c; continue }
            if (c == "(") {
                if (depth == 0) { cmd = pre; sub(/^.*[^A-Za-z0-9_]/, "", cmd); cmd = tolower(cmd); a1 = ""; a1done = 0 }
                else if (depth == 1 && a1 != "") a1done = 1
                depth++; continue
            }
            if (c == ")") {
                depth--
                if (depth == 0) { pre = ""; a1done = 0; a1 = "" }
                continue
            }
            if (depth == 0) { pre = pre c; continue }
            if (depth == 1 && !a1done) { if (c == " " || c == "\t") { if (a1 != "") a1done = 1 } else a1 = a1 c }
        }
        if (depth == 0) pre = pre " "
        else if (depth == 1 && a1 != "") a1done = 1
        if (bad) print NR ": " line
    }' "$1"
}

FAILED=0
row() {   # row ID OK(0/1) TEXT [DETAIL]
    if [ "$2" -eq 0 ]; then echo "  [PASS] $1 $3"
    else echo "  [FAIL] $1 $3"; [ -n "${4:-}" ] && printf '%s\n' "$4" | sed 's/^/         /'; FAILED=1; fi
}

run_check() {
    R=$ROOT
    echo "check_usbhid_move.sh over $R"

    # ---- the parsers themselves, on known lines: a parser that errors must fail
    # the run, never pass a row by printing nothing
    want=$(printf 'parsed\tstdint.h\nparsed\taminds/am_packet.h\nunparsed\t\nparsed\tusbhid/am_keymap.h\n')
    got=$(printf 'a.c:1:#include <stdint.h>\na.c:2:  #  include "aminds/am_packet.h"   /* x */\na.c:3:#include AM_X\na.c:4:#include "usbhid/am_keymap.h"\n' | classify_includes 2>&1 | cut -f1,2)
    fi_got=$(printf 'a.c:4:#include "usbhid/am_keymap.h"\nb.c:1:#include "am_pad_quirk.h"\nc.c:1:#include "am_x.h"\n' | classify_includes 2>/dev/null | foreign_filter 2>/dev/null | cut -d: -f1 | tr '\n' ' ')
    ptmp=$(mktemp "${TMPDIR:-/tmp}/check_usbhid_move.cm.XXXXXX")
    printf 'add_executable(test_am_keymap\n    src/hal/usbhid/am_keymap.c)\ntarget_include_directories(aminds_machine PUBLIC include src/hal/usbhid)\n# src/hal/usbhid in a comment\nset(X "src/hal/usbhid")\n' > "$ptmp"
    cm_got=$(cmake_usbhid_outside "$ptmp" 2>&1 | cut -d: -f1 | tr '\n' ' ')
    ca_got=$(cmake_args "$ptmp" add_executable test_am_keymap 2>&1 | tr '\n' ' ')
    rm "$ptmp"
    ok=0
    [ "$got" = "$want" ] || ok=1
    [ "$fi_got" = "a.c b.c " ] || ok=1
    [ "$cm_got" = "3 5 " ] || ok=1
    [ "$ca_got" = "src/hal/usbhid/am_keymap.c " ] || ok=1
    row P0 $ok "the include parser and the CMake readers give the known answers on known lines" "classify: $(printf '%s' "$got" | tr '\t\n' ',;') foreign: $fi_got cmake: $cm_got args: $ca_got"

    # ---- M1
    d=""; ok=0
    [ "$(listing "$R/firmware/rp2040/src")" = "main.c" ] || { ok=1; d="firmware/rp2040/src: $(listing "$R/firmware/rp2040/src")"; }
    [ "$(listing "$R/firmware/rp2040/include")" = "tusb_config.h" ] || { ok=1; d="$d
firmware/rp2040/include: $(listing "$R/firmware/rp2040/include")"; }
    if [ -e "$R/firmware/rp2040/tests" ]; then ok=1; d="$d
firmware/rp2040/tests exists"; fi
    row M1 $ok "firmware/rp2040/ keeps only src/main.c and include/tusb_config.h; firmware/rp2040/tests/ is gone" "$d"

    # ---- M2
    want_u=$(sorted_words $(for u in $UNITS; do printf '%s.c %s.h ' "$u" "$u"; done))
    want_t=$(sorted_words $TESTS)
    got_u=$(listing "$R/src/hal/usbhid"); got_t=$(listing "$R/tests/hal/usbhid")
    d=""; ok=0
    [ "$got_u" = "$want_u" ] || { ok=1; d="src/hal/usbhid: $got_u"; }
    [ "$got_t" = "$want_t" ] || { ok=1; d="$d
tests/hal/usbhid: $got_t"; }
    row M2 $ok "src/hal/usbhid/ holds exactly the ten units and their ten headers; tests/hal/usbhid/ exactly the four tests" "$d"

    # ---- M3
    files=""
    for f in "$R"/src/hal/usbhid/*.c "$R"/src/hal/usbhid/*.h; do [ -f "$f" ] && files="$files $f"; done
    d=$(include_lines $files | classify_includes | awk -F '\t' -v std="$STD_HEADERS" -v units="$UNITS" -v root="$R/" '
            BEGIN { n = split(std, a, " "); for (i = 1; i <= n; i++) ok[a[i]] = 1
                    n = split(units, a, " "); for (i = 1; i <= n; i++) ok[a[i] ".h"] = 1 }
            { l = $3; if (index(l, root) == 1) l = substr(l, length(root) + 1)
              if ($1 == "unparsed") print "unparsed: " l
              else if (!($2 in ok)) print "not portable: " l }')
    [ -z "$d" ]; row M3 $? "every #include in src/hal/usbhid/ parses and names <stdint.h>, <stdbool.h>, <stddef.h>, <string.h>, \"aminds/am_packet.h\" or a header of the folder" "$d"

    # ---- M4
    F="$R/firmware/rp2040/CMakeLists.txt"; d=""; ok=0
    if [ -f "$F" ]; then
        got=$(cmake_args "$F" add_executable aminds_kbd | sort | tr '\n' ' ' | sed 's/ $//')
        want=$(sorted_words src/main.c $(for u in $UNITS; do printf '${AMINDS_USBHID}/%s.c ' "$u"; done))
        [ "$got" = "$want" ] || { ok=1; d="add_executable(aminds_kbd): $got"; }
        set_line=$(cmake_args "$F" set AMINDS_USBHID | tr '\n' ' ' | sed 's/ $//')
        [ "$set_line" = '${CMAKE_SOURCE_DIR}/../../src/hal/usbhid' ] || { ok=1; d="$d
set(AMINDS_USBHID): $set_line"; }
        inc=$(cmake_args "$F" target_include_directories aminds_kbd | tr '\n' ' ' | sed 's/ $//')
        [ "$inc" = 'PRIVATE include ${AMINDS_USBHID} ${CMAKE_SOURCE_DIR}/../../include' ] || { ok=1; d="$d
target_include_directories(aminds_kbd): $inc"; }
    else ok=1; d="no firmware/rp2040/CMakeLists.txt"; fi
    row M4 $ok "the RP2040 build names src/main.c and the ten units as \${AMINDS_USBHID}/am_<unit>.c, AMINDS_USBHID is src/hal/usbhid, its includes are include, \${AMINDS_USBHID}, ../../include" "$d"

    # ---- M5
    mfiles=$(find "$R/src/machine" "$R/include" "$R/reference" -type f 2>/dev/null | sort)
    d=""
    [ -z "$mfiles" ] || d=$(foreign_includes $mfiles | sed "s|^$R/||")
    if [ -f "$R/CMakeLists.txt" ]; then
        c=$(cmake_usbhid_outside "$R/CMakeLists.txt")
        [ -z "$c" ] || d="$d
CMakeLists.txt:$c"
    else d="$d
no CMakeLists.txt"; fi
    d=$(printf '%s' "$d" | sed '/^$/d')
    [ -z "$d" ]; row M5 $? "HAL-only: no unit header or usbhid path included under src/machine/, include/, reference/; src/hal/usbhid in the root CMakeLists.txt only in the six unit-test targets" "$d"

    # ---- M6 (amended by name by R0573, KB-12.6)
    P="$R/src/hal/rpi4/CMakeLists.txt"; d=""
    if [ -f "$P" ]; then
        # the file without its if(AMINDS_USB_KBD) ... endif() block (line numbers kept), and that block's text
        # [R0574, MJ-11.6, 2026-11-29: the file without its if(AMINDS_USB_KBD) and if(AMINDS_USB_PTR) blocks; the second block's text is read apart]
        # [R0576, OP-3.7, 2026-12-01: and without its if(AMINDS_USB_PAD) block, read apart below]
        outside=$(awk 'BEGIN{b=0} /^if\((AMINDS_USB_KBD|AMINDS_USB_PTR|AMINDS_USB_PAD)\)/ {b=1; print ""; next} b && /^endif\(\)/ {b=0; print ""; next} b {print ""; next} {print}' "$P")
        inside=$(awk 'BEGIN{b=0} /^if\(AMINDS_USB_KBD\)/ {b=1; next} b && /^endif\(\)/ {b=0; next} b {print}' "$P")
        insidep=$(awk 'BEGIN{b=0} /^if\(AMINDS_USB_PTR\)/ {b=1; next} b && /^endif\(\)/ {b=0; next} b {print}' "$P")
        insided=$(awk 'BEGIN{b=0} /^if\(AMINDS_USB_PAD\)/ {b=1; next} b && /^endif\(\)/ {b=0; next} b {print}' "$P")
        d=$(printf '%s\n' "$outside" | $GREP -an 'usbhid' | sed 's|^|src/hal/rpi4/CMakeLists.txt:|')
        for u in $UNITS; do
            h=$(printf '%s\n' "$outside" | sed 's/^[[:space:]]*#.*$//' | $GREP -anF "$u.c" | sed 's|^|src/hal/rpi4/CMakeLists.txt:|')
            [ -z "$h" ] || d="$d
$h"
        done
        got_k=$(printf '%s\n' "$inside" | $GREP -ao 'usbhid/[A-Za-z0-9_]*\.c' | sed 's|usbhid/||; s|\.c$||' | sort -u | tr '\n' ' ' | sed 's/ $//')
        want_k=$(sorted_words $KBD_UNITS)
        [ "$got_k" = "$want_k" ] || d="$d
src/hal/rpi4/CMakeLists.txt: the if(AMINDS_USB_KBD) block names the units [$got_k], the six of KB-3.10 are [$want_k]"
        h=$(printf '%s\n' "$inside" | $GREP -an '\.\./usbhid\|[^/]usbhid[^/]' | $GREP -av 'AMINDS_ROOT}/src/hal/usbhid/' | sed 's|^|src/hal/rpi4/CMakeLists.txt (the keyboard block):|')
        [ -z "$h" ] || d="$d
$h"
        # R0574 (MJ-11.6): the if(AMINDS_USB_PTR) block names exactly the four units of MJ-3.8, and no usbhid path but ${AMINDS_ROOT}/src/hal/usbhid/
        got_p=$(printf '%s\n' "$insidep" | $GREP -ao 'usbhid/[A-Za-z0-9_]*\.c' | sed 's|usbhid/||; s|\.c$||' | sort -u | tr '\n' ' ' | sed 's/ $//')
        want_p=$(sorted_words $PTR_UNITS)
        [ "$got_p" = "$want_p" ] || d="$d
src/hal/rpi4/CMakeLists.txt: the if(AMINDS_USB_PTR) block names the units [$got_p], the four of MJ-3.8 are [$want_p]"
        h=$(printf '%s\n' "$insidep" | $GREP -an '\.\./usbhid\|[^/]usbhid[^/]' | $GREP -av 'AMINDS_ROOT}/src/hal/usbhid/' | sed 's|^|src/hal/rpi4/CMakeLists.txt (the pointing block):|')
        [ -z "$h" ] || d="$d
$h"
        # R0576 (OP-3.7): the if(AMINDS_USB_PAD) block names exactly am_hid_descriptor (the walk's K flags), and no usbhid path but ${AMINDS_ROOT}/src/hal/usbhid/ (an empty block, the option absent, names none)
        got_d=$(printf '%s\n' "$insided" | $GREP -ao 'usbhid/[A-Za-z0-9_]*\.c' | sed 's|usbhid/||; s|\.c$||' | sort -u | tr '\n' ' ' | sed 's/ $//')
        if [ -n "$insided" ]; then
            want_d=$(sorted_words $PAD_UNITS)
            [ "$got_d" = "$want_d" ] || d="$d
src/hal/rpi4/CMakeLists.txt: the if(AMINDS_USB_PAD) block names the units [$got_d], R0576's OP-3.6 names [$want_d]"
        fi
        h=$(printf '%s\n' "$insided" | $GREP -an '\.\./usbhid\|[^/]usbhid[^/]' | $GREP -av 'AMINDS_ROOT}/src/hal/usbhid/' | sed 's|^|src/hal/rpi4/CMakeLists.txt (the pad block):|')
        [ -z "$h" ] || d="$d
$h"
    else d="no src/hal/rpi4/CMakeLists.txt"; fi
    pfiles=""
    for f in "$R"/src/hal/rpi4/*.c "$R"/src/hal/rpi4/*.h "$R"/src/hal/rpi4/*.S "$R"/src/hal/*.c "$R"/src/hal/*.h; do
        [ -f "$f" ] && pfiles="$pfiles $f"
    done
    if [ -n "$pfiles" ]; then
        h=$(foreign_includes $pfiles | sed "s|^$R/||" | awk '{
            f = $0; sub(/:.*$/, "", f); sub(/^.*\//, "", f)
            t = $0; sub(/^[^:]*:[0-9]+:/, "", t); n = t; sub(/^[^"<]*["<]/, "", n); sub(/[">].*$/, "", n)
            ok = (f == "usb_host.h" && n ~ /^\.\.\/usbhid\/(am_hid_report|am_hid_mount|am_kbd_state|am_packetizer|am_mouse_report|am_pad_report|am_hid_descriptor)\.h$/) || (f == "usb_boot.c" && n ~ /^\.\.\/usbhid\/(am_keymap|am_hostmap|am_hid_descriptor|am_pad_quirk)\.h$/) || (f == "am_hid_select.h" && n ~ /^\.\.\/usbhid\/(am_hid_descriptor|am_pad_report)\.h$/)
            if (!ok) print }')
        [ -z "$h" ] || d="$d
$h"
    fi
    d=$(printf '%s' "$d" | sed '/^$/d')
    [ -z "$d" ]; row M6 $? "no Pi image links a unit but, under AMINDS_USB_KBD (R0573, KB-12.6), the six of KB-3.10 in the if(AMINDS_USB_KBD) block and, under AMINDS_USB_PTR (R0574, MJ-11.6), the four of MJ-3.8 in the if(AMINDS_USB_PTR) block and, under AMINDS_USB_PAD (R0576, OP-3.7), am_hid_descriptor in the if(AMINDS_USB_PAD) block of src/hal/rpi4/CMakeLists.txt; only usb_host.h, usb_boot.c and am_hid_select.h include their headers (by name); no other src/hal/rpi4/*.{c,h,S} or src/hal/*.{c,h} includes a unit header or a usbhid path" "$d"

    # ---- M7
    S="$R/tools/check_rpi4_driver_syntax.sh"; d=""; ok=0
    if [ -f "$S" ]; then
        fw=$($GREP -a '^FW=' "$S")
        case "$fw" in *'-I $ROOT/src/hal/usbhid'*) ;; *) ok=1; d="FW does not carry -I \$ROOT/src/hal/usbhid";; esac
        case "$fw" in *firmware/rp2040/include*) ok=1; d="$d
FW still carries firmware/rp2040/include";; esac
        for u in $UNITS; do
            $GREP -aqFx "\$CC \$FW \"\$ROOT/src/hal/usbhid/$u.c\"" "$S" || { ok=1; d="$d
no compile line for $u.c"; }
        done
    else ok=1; d="no tools/check_rpi4_driver_syntax.sh"; fi
    d=$(printf '%s' "$d" | sed '/^$/d')
    row M7 $ok "the freestanding syntax check reads src/hal/usbhid and compiles each of the ten units from it" "$d"

    return $FAILED
}

run_selftest() {
    T=$(mktemp -d "${TMPDIR:-/tmp}/check_usbhid_move.XXXXXX") || { echo "  [FAIL] no scratch directory"; exit 2; }
    trap 'rm -r "$T"' EXIT
    P="$T/pristine"
    mkdir -p "$P/firmware" "$P/src/hal/rpi4" "$P/src/hal/usbhid" "$P/tests/hal" "$P/tools"
    cp -R "$ROOT/firmware/rp2040" "$P/firmware/rp2040"
    [ -d "$ROOT/src/hal/usbhid" ] && cp -R "$ROOT/src/hal/usbhid/." "$P/src/hal/usbhid/"
    [ -d "$ROOT/tests/hal/usbhid" ] && cp -R "$ROOT/tests/hal/usbhid" "$P/tests/hal/usbhid"
    cp -R "$ROOT/src/machine" "$P/src/machine"
    cp -R "$ROOT/include" "$P/include"
    cp -R "$ROOT/reference" "$P/reference"
    cp "$ROOT/src/hal/rpi4/CMakeLists.txt" "$P/src/hal/rpi4/"
    for f in "$ROOT"/src/hal/rpi4/*.c "$ROOT"/src/hal/rpi4/*.h "$ROOT"/src/hal/rpi4/*.S; do [ -f "$f" ] && cp "$f" "$P/src/hal/rpi4/"; done
    for f in "$ROOT"/src/hal/*.c "$ROOT"/src/hal/*.h; do [ -f "$f" ] && cp "$f" "$P/src/hal/"; done
    cp "$ROOT/tools/check_rpi4_driver_syntax.sh" "$P/tools/"
    cp "$ROOT/CMakeLists.txt" "$P/"

    SFAIL=0
    out=$(sh "$SELF" --root "$P" 2>&1); rc=$?
    if [ $rc -eq 0 ]; then echo "  [PASS] the unmutated copy passes every row"
    else echo "  [FAIL] the unmutated copy fails:"; printf '%s\n' "$out" | $GREP -a '\[FAIL\]' | sed 's/^/       /'; SFAIL=1; fi

    first_machine_c=""
    for f in "$P"/src/machine/*.c; do [ -f "$f" ] && { first_machine_c=${f##*/}; break; }; done

    for m in MU1:M1 MU2a:M2 MU2b:M2 MU3a:M3 MU3b:M3 MU3c:M3 MU4:M4 MU5a:M5 MU5b:M5 MU5c:M5 MU6a:M6 MU6b:M6 MU6c:M6 MU6d:M6 MU6e:M6 MU6f:M6 MU6g:M6 MU6h:M6 MU6i:M6 MU6j:M6 MU6k:M6 MU6l:M6 MU7:M7; do
        id=${m%%:*}; want=${m#*:}
        M="$T/$id"; cp -R "$P" "$M"
        case $id in
            MU1)  tgt=firmware/rp2040/src/am_keymap.c; cp "$M/src/hal/usbhid/am_keymap.c" "$M/$tgt"; what="src/hal/usbhid/am_keymap.c copied into firmware/rp2040/src/" ;;
            MU2a) tgt=src/hal/usbhid/am_pad_quirk.h; rm "$M/$tgt"; what="src/hal/usbhid/am_pad_quirk.h removed" ;;
            MU2b) tgt=src/hal/usbhid/am_extra.c; printf 'int am_extra;\n' > "$M/$tgt"; what="src/hal/usbhid/am_extra.c added" ;;
            MU3a) tgt=src/hal/usbhid/am_keymap.c; printf '#include "tusb.h"\n' >> "$M/$tgt"; what='#include "tusb.h" appended to am_keymap.c' ;;
            MU3b) tgt=src/hal/usbhid/am_hid_mount.c; printf '#include <stdio.h>\n' >> "$M/$tgt"; what='#include <stdio.h> appended to am_hid_mount.c' ;;
            MU3c) tgt=src/hal/usbhid/am_packetizer.c; printf '#include AM_EXTRA_HEADER\n' >> "$M/$tgt"; what='#include AM_EXTRA_HEADER appended to am_packetizer.c' ;;
            MU4)  tgt=firmware/rp2040/CMakeLists.txt; sed 's|${AMINDS_USBHID}/am_keymap\.c|src/am_keymap.c|' "$P/$tgt" > "$M/$tgt"; what="am_keymap.c's line of the RP2040 build rewritten to src/am_keymap.c" ;;
            MU5a) tgt=src/machine/$first_machine_c; printf '#include "am_keymap.h"\n' >> "$M/$tgt"; what="#include \"am_keymap.h\" appended to src/machine/$first_machine_c" ;;
            MU5b) tgt=CMakeLists.txt; sed 's|^target_include_directories(aminds_machine PUBLIC include)$|target_include_directories(aminds_machine PUBLIC include ${CMAKE_SOURCE_DIR}/src/hal/usbhid)|' "$P/$tgt" > "$M/$tgt"; what='${CMAKE_SOURCE_DIR}/src/hal/usbhid added to target_include_directories(aminds_machine PUBLIC include)' ;;
            MU6a) tgt=src/hal/rpi4/CMakeLists.txt; awk 'BEGIN{d=0} {print} !d && /^add_executable\(/ {print "    ${CMAKE_CURRENT_SOURCE_DIR}/../usbhid/am_keymap.c"; d=1}' "$P/$tgt" > "$M/$tgt"; what='${CMAKE_CURRENT_SOURCE_DIR}/../usbhid/am_keymap.c added to the first add_executable of src/hal/rpi4/CMakeLists.txt' ;;
            MU6b) tgt=src/hal/rpi4/kbd_input.c; printf '#include "am_keymap.h"\n' >> "$M/$tgt"; what='#include "am_keymap.h" appended to src/hal/rpi4/kbd_input.c' ;;
            MU6c) tgt=src/hal/am_input_bridge.c; printf '#include "usbhid/am_hid_report.h"\n' >> "$M/$tgt"; what='#include "usbhid/am_hid_report.h" appended to src/hal/am_input_bridge.c' ;;
            MU5c) tgt=CMakeLists.txt; printf 'add_executable(r0573_other_target src/hal/usbhid/am_keymap.c)\n' | cat "$P/$tgt" - > "$M/$tgt"; what='an add_executable of a target outside the R0573 and six names that lists src/hal/usbhid/am_keymap.c' ;;
            MU6d) tgt=src/hal/rpi4/CMakeLists.txt; awk '{print} /^if\(AMINDS_USB_KBD\)/ {print "    target_sources(aminds_rpi4_boot PRIVATE ${AMINDS_ROOT}/src/hal/usbhid/am_pad_quirk.c)"}' "$P/$tgt" > "$M/$tgt"; what='am_pad_quirk.c added inside the if(AMINDS_USB_KBD) block (a seventh unit)' ;;
            MU6e) tgt=src/hal/rpi4/usb_kbd.c; printf '#include "../usbhid/am_pad_quirk.h"\n' >> "$M/$tgt"; what='#include "../usbhid/am_pad_quirk.h" appended to usb_kbd.c' ;;
            MU6f) tgt=src/hal/rpi4/CMakeLists.txt; sed 's| ${AMINDS_ROOT}/src/hal/usbhid/am_hostmap\.c||g' "$P/$tgt" > "$M/$tgt"; what='am_hostmap.c removed from the if(AMINDS_USB_KBD) block (five of the six)' ;;
            MU6h) tgt=src/hal/rpi4/CMakeLists.txt; sed 's| ${AMINDS_ROOT}/src/hal/usbhid/am_pad_quirk\.c||g' "$P/$tgt" > "$M/$tgt"; what='am_pad_quirk.c removed from the if(AMINDS_USB_PTR) block (three of the four; R0574, MJ-11.6)' ;;
            MU6i) tgt=src/hal/rpi4/kbd_input.c; printf '#include "../usbhid/am_mouse_report.h"\n' >> "$M/$tgt"; what='#include "../usbhid/am_mouse_report.h" appended to kbd_input.c (a file that is not usb_host.h; R0574)' ;;
            MU6j) tgt=src/hal/rpi4/CMakeLists.txt; sed 's|^\(    target_sources(aminds_rpi4_boot PRIVATE usb_ptr\.c\)$|\1 ${AMINDS_ROOT}/src/hal/usbhid/am_hostmap.c|' "$P/$tgt" > "$M/$tgt"; what='am_hostmap.c named in the if(AMINDS_USB_PTR) block (a fifth unit; R0574)' ;;
            MU6k) tgt=src/hal/rpi4/am_hid_select.h; printf '#include "../usbhid/am_keymap.h"\n' >> "$M/$tgt"; what='#include "../usbhid/am_keymap.h" appended to am_hid_select.h (a third unit header; R0576)' ;;
            MU6l) tgt=src/hal/rpi4/CMakeLists.txt; sed 's|^    target_sources(aminds_rpi4_boot PRIVATE am_hid_select\.c)$|    target_sources(aminds_rpi4_boot PRIVATE am_hid_select.c ${AMINDS_ROOT}/src/hal/usbhid/am_pad_quirk.c)|' "$P/$tgt" > "$M/$tgt"; what='am_pad_quirk.c named in the if(AMINDS_USB_PAD) block (a second unit; R0576)' ;;
            MU6g) tgt=src/hal/rpi4/kbd_input.c; printf '#include "../usbhid/am_hostmap.h"\n' >> "$M/$tgt"; what='#include "../usbhid/am_hostmap.h" appended to kbd_input.c (a file that is not usb_boot.c)' ;;
            MU7)  tgt=tools/check_rpi4_driver_syntax.sh; $GREP -avFx '$CC $FW "$ROOT/src/hal/usbhid/am_keymap.c"' "$P/$tgt" > "$M/$tgt"; what="am_keymap.c's compile line removed from the syntax check" ;;
        esac
        # The mutant must have changed the tree, or it proves nothing.
        if [ -e "$P/$tgt" ] && [ -e "$M/$tgt" ] && cmp -s "$P/$tgt" "$M/$tgt"; then
            echo "  [FAIL] $id ($what): not applied, the file is unchanged"; SFAIL=1; rm -r "$M"; continue
        fi
        out=$(sh "$SELF" --root "$M" 2>&1); rc=$?
        rows=$(printf '%s\n' "$out" | sed -n 's/^  \[FAIL\] \(M[0-9]\) .*/\1/p' | tr '\n' ' ' | sed 's/ $//')
        if [ $rc -ne 0 ] && printf '%s\n' "$out" | $GREP -aq "^  \[FAIL\] $want "; then
            echo "  [PASS] $id killed by $want ($what; failing rows: $rows)"
        else
            echo "  [FAIL] $id survived ($what; exit $rc, failing rows: ${rows:-none}; $want should fail)"; SFAIL=1
        fi
        rm -r "$M"
    done
    if [ $SFAIL -eq 0 ]; then echo "  [PASS] check_usbhid_move.sh --selftest: the unmutated copy passes and all 23 mutants are killed, each by its own row"; fi
    return $SFAIL
}

if [ "$MODE" = selftest ]; then run_selftest; exit $?; fi
run_check; exit $?
