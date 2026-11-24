#!/usr/bin/env bash
#
# R0452 - THE DISK SENSE LINES' STRUCTURAL CHECK (ADR-0055 D5, the
# structural clause).
#
# ADR-0055 D3 makes a stale sense answer UNOBSERVABLE to the guest rather
# than impossible to store: CIA-A's port_a_input bits 2-5 are a cache of
# the wiring, rewritten from CIA-B's SEL0* pin immediately before every
# guest read of CIA-A PRA. That guarantee rests on four facts about WHERE
# code sits, which no running-machine test can assert - a second writer
# or a second reader would be silent, plausible and wrong. They are
# checked here in the counted-writer-set idiom of
# check_blitter_structure.sh (2)/(3) and check_bus_discipline.sh (4):
#
#   (1) `port_a_input` is ASSIGNED only in src/machine/am_cia.c. Any other
#       writer could put a value in bits 2-5 that the next PRA read would
#       overwrite - or in PA0, which memory re-derives the overlay from.
#       "Assigned" is every C assignment operator (=, the ten compound
#       forms) and ++/-- in either position (C17 6.5.2.4/6.5.3.1 define
#       them as assignments).
#
#   (2) `am_cia_port_a_input_bits(` is called from exactly ONE function,
#       am_chipset_disk_sense, and there with the literal mask `0x3Cu`
#       (C-2) - so PA0 (OVL), PA1 (LED), PA6 and PA7 cannot be reached from
#       the disk path. Any reference counts, not only a call: taking the
#       function's address elsewhere is a second caller in waiting.
#
#   (3) `am_chipset_disk_sense(` is referenced from exactly ONE site, in
#       src/machine/am_memory.c's CIA read dispatch (timed_byte_read, D3's
#       named site) - the refresh happens before a guest PRA read and
#       nowhere else.
#
#   (4) Every `am_cia_port_a_pin(` call passes a LITERAL bit, and no bit
#       2-5 unless the CIA argument is `cia_b` - nothing in the model reads
#       CIA-A's sense bits through the pin accessor, where they would be
#       as stale as the last PRA read (C-1).
#
#   (5) [R0570 (ADR-0091 D4.4, ADR-0055 Amendment A2; RATIFIED by Francesco
#       2026-11-24, "a: sì, ratifico (Recommended)"; spec 5.3), amended
#       where it lives] am_chipset_disk_sense's two value forms, in their
#       one shape: under `#ifdef AM_EXT_DRIVES` the value is the bus's
#       composition taken as it comes, `value = sense_bits;`; in its `#else`
#       the select applied here, `value = sel0 ? (uint8_t)0x3Cu :
#       sense_bits;`; then the ONE call of clause (2), on its own line, with
#       the literal mask, after both. A tree without the XD branch is read
#       as before (the #else form alone).
#
# SCOPE: every .c and .h under src/ (D5, m-5: the HAL includes am_cia.h,
# and a future fire-button driver would write PA6/PA7) AND include/. The
# second tree is scanned deliberately and the reason is recorded here and
# in the release's Gate 3 notes: include/ holds `static inline` functions
# (eleven in include/aminds/ at R0452) that are code compiled into every
# src/ translation unit that includes them - a writer or a caller placed
# in one is exactly the site D5 forbids, and a src/-only scan would not
# see it. The field and the three declarations live there too; they are
# declarations, not writers or calls, and are excluded as such. tests/ is
# out of scope (D5): test_cia_core.c writes the field legitimately.
#
# DECLARATIONS AND DEFINITIONS ARE EXCLUDED BEFORE COUNTING: a line that
# begins at column 0 with a return type and the function's name is the
# prototype or the definition's head, not a site. Every other occurrence
# of the name is a site.
#
# FAIL-CLOSED ARGUMENT PARSING: clauses (2) and (4) read a call's
# arguments from its own line with no nested parentheses. A call the
# check cannot read that way - split over lines, or with a cast inside -
# is reported as a FAILURE, never skipped: write the call plainly or
# extend the check. `(uint8_t)0x3Cu` therefore fails (2) although it is
# the same value; the literal is pinned as a spelling on purpose.
#
# COMMENTS ARE STRIPPED BEFORE EVERY GREP (cc -fpreprocessed -dD -E, the
# check_blitter_structure.sh way), so prose - this file's, the ADR's
# quoted in a header - cannot trip it. If the stripper produces nothing
# for any file in scope the check FAILS LOUDLY rather than passing on
# unstripped or missing text (R0387's rule).
#
# NAMED BLIND SPOTS (recorded, not hidden): a write through a pointer to
# the field (`uint8_t *p = &cia->port_a_input; *p = 0;`), a memcpy/memset
# over a whole am_cia_t, and a call through a macro defined OUTSIDE the
# scanned trees are not seen. None exists; the first two are also how
# am_cia_init itself works (memset), which is inside am_cia.c.

set -u
FAIL=0
STRIP_CC="${CC:-cc}"
US=$'\x1f'

echo "R0452 disk sense structural check (ADR-0055 D5)"

files=$(find src include -type f \( -name '*.c' -o -name '*.h' \) 2>/dev/null | LC_ALL=C sort)
if [ -z "$files" ]; then
    echo "  [FAIL] no .c/.h files found under src/ and include/ - run from the"
    echo "         repository root (verify does); the check cannot run"
    exit 1
fi

# One stream for the whole scope: FILE <US> ENCLOSING-FUNCTION <US> CODE.
# The enclosing function is the last column-0 line with a '(' seen before
# the line - check_blitter_structure.sh (3)'s own attribution rule.
stream=""
nfiles=0
for f in $files; do
    code=$("$STRIP_CC" -x c -fpreprocessed -dD -E "$f" 2>/dev/null)
    if [ -z "$code" ]; then
        echo "  [FAIL] could not strip comments from $f with"
        echo "         '$STRIP_CC -x c -fpreprocessed -dD -E' - the check cannot run,"
        echo "         and is reported as failed rather than silently skipped"
        exit 1
    fi
    stream+=$(printf '%s\n' "$code" | awk -v F="$f" -v US="$US" '
        /^[A-Za-z_].*\(/ {
            h = $0; sub(/\(.*/, "", h)
            n = split(h, a, /[^A-Za-z0-9_]+/)
            fn = (a[n] != "") ? a[n] : a[n - 1]
        }
        { print F US fn US $0 }')
    stream+=$'\n'
    nfiles=$((nfiles + 1))
done

# refs NAME - every non-declaration line mentioning NAME as an
# identifier, as FILE <US> FN <US> OCCURRENCES <US> CODE.
refs() {
    printf '%s\n' "$stream" | awk -F"$US" -v N="$1" -v US="$US" '
        {
            code = $3
            id = "(^|[^A-Za-z0-9_])" N "([^A-Za-z0-9_]|$)"
            if (code !~ id) next
            decl = "^((static|extern|inline)[ \t]+)*(const[ \t]+)?(am_status_t|int|uint8_t|void)[ \t]+[*]*" N "[ \t]*\\("
            if (code ~ decl) next
            t = code; k = 0
            while (match(t, N)) {
                pre = (RSTART > 1) ? substr(t, RSTART - 1, 1) : ""
                post = substr(t, RSTART + RLENGTH, 1)
                if (pre !~ /[A-Za-z0-9_]/ && post !~ /[A-Za-z0-9_]/) k++
                t = substr(t, RSTART + RLENGTH)
            }
            print $1 US $2 US k US code
        }'
}

trim() { printf '%s' "$1" | sed -E 's/^[[:space:]]+//; s/[[:space:]]+$//'; }

# --- (1) port_a_input's writers ----------------------------------------
writers=$(printf '%s\n' "$stream" | awk -F"$US" -v US="$US" '
    {
        code = $3
        post = "(^|[^A-Za-z0-9_])port_a_input[ \t]*(=([^=]|$)|[-+*/%&|^]=|<<=|>>=|[+][+]|--)"
        pre = "([+][+]|--)[ \t]*([A-Za-z_][A-Za-z0-9_]*[ \t]*(->|[.])[ \t]*)*port_a_input([^A-Za-z0-9_]|$)"
        if (code ~ post || code ~ pre) print $1 US $2
    }')
nw=$(printf '%s' "$writers" | grep -c . || true)
outside=$(printf '%s\n' "$writers" | awk -F"$US" 'NF && $1 != "src/machine/am_cia.c" { print "           " $1 " in " $2 "()" }')
inside=$(printf '%s\n' "$writers" | awk -F"$US" 'NF && $1 == "src/machine/am_cia.c" { print $2 }' | sort -u | tr '\n' ' ')
if [ -z "$outside" ] && [ "$nw" -ge 1 ]; then
    echo "  [PASS] port_a_input is assigned only in src/machine/am_cia.c ($nw assignments,"
    echo "         in: $inside) - scanned $nfiles files under src/ and include/,"
    echo "         comments stripped; no other module can write the sense bits or"
    echo "         PA0 behind the derivation's back (ADR-0055 D5 (1))"
else
    if [ "$nw" -lt 1 ]; then
        echo "  [FAIL] no assignment of port_a_input found at all, not even am_cia.c's own -"
        echo "         the scan is not seeing the code, so a pass would be vacuous"
    else
        echo "  [FAIL] port_a_input is assigned outside src/machine/am_cia.c:"
        printf '%s\n' "$outside"
        echo "         ADR-0055 D5: the field has one writer module; board wiring goes"
        echo "         through am_cia_port_a_input_bits"
    fi
    FAIL=1
fi

# --- (2) am_cia_port_a_input_bits: TWO named functions, each PAIRED to
#         its own literal mask -------------------------------------------
#
# R0471 (ADR-0055 Amendment A1, ratified 2026-09-19) admits the second
# caller D5's clause anticipated BY NAME: "a future fire-button driver
# would write PA6/PA7". That driver exists now, so the fence is widened
# deliberately - by exactly one function, with exactly one mask.
#
# THE PAIRING IS THE POINT, and it is a repair the third blind Gate 2
# forced (B-2): an earlier wording said "two named functions with their two
# literal masks" WITHOUT pairing them, which would admit
# am_chipset_disk_sense(..., 0xC0u, ...) - the disk derivation writing the
# fire buttons, the outcome ADR-0055 A1.3 rejects outright. Name and mask
# are checked TOGETHER, per call, so each caller reaches only its own bits.
# The two masks are disjoint: 0x3Cu is the four disk sense lines, 0xC0u is
# PA6/PA7.
declare -A ALLOWED_MASK=(
    ["am_chipset_disk_sense"]="0x3Cu"
    ["am_chipset_fire_pins"]="0xC0u"
)
r=$(refs am_cia_port_a_input_bits)
bad=""
fns=""
total=0
while IFS="$US" read -r rf rfn rk rcode; do
    [ -z "$rf" ] && continue
    total=$((total + rk))
    fns="$fns$rf:$rfn "
    want="${ALLOWED_MASK[$rfn]:-}"
    if [ "$rf" != "src/machine/am_chipset.c" ] || [ -z "$want" ]; then
        bad="$bad
           referenced from $rf in $rfn() - not one of the two admitted
           callers (am_chipset_disk_sense, am_chipset_fire_pins)"
        want="-none-"
    fi
    calls=$(printf '%s\n' "$rcode" | grep -oE 'am_cia_port_a_input_bits[[:space:]]*\([^()]*\)' || true)
    nc=$(printf '%s' "$calls" | grep -c . || true)
    if [ "$nc" -ne "$rk" ]; then
        bad="$bad
           $rf: a reference the check cannot read as a one-line call with plain
           arguments (fail-closed): $(trim "$rcode")"
        continue
    fi
    while read -r call; do
        [ -z "$call" ] && continue
        args=$(printf '%s' "$call" | sed -E 's/^[^(]*\((.*)\)$/\1/')
        nargs=$(printf '%s' "$args" | awk -F, '{ print NF }')
        mask=$(trim "$(printf '%s' "$args" | awk -F, '{ print $2 }')")
        if [ "$nargs" -ne 3 ] || [ "$mask" != "$want" ]; then
            bad="$bad
           $rf: $rfn() passes mask '$mask', not its own literal '$want': $call"
        fi
    done <<< "$calls"
done <<< "$r"
if [ "$total" -ge 1 ] && [ -z "$bad" ]; then
    echo "  [PASS] am_cia_port_a_input_bits is referenced from exactly the two"
    echo "         admitted functions ($total call(s)), each PAIRED to its own literal"
    echo "         mask: am_chipset_disk_sense with 0x3Cu, keeping PA0 (OVL), PA1, PA6"
    echo "         and PA7 out of the disk path's reach; am_chipset_fire_pins with"
    echo "         0xC0u, keeping the fire buttons out of the disk derivation's"
    echo "         (ADR-0055 D5 (2), C-2, and Amendment A1)"
else
    echo "  [FAIL] am_cia_port_a_input_bits: $total reference(s), at: $fns$bad"
    [ "$total" -lt 1 ] && echo "           (no call at all - D3's derivation has lost its writer)"
    echo "         ADR-0055 D5 as amended: am_chipset_disk_sense with 0x3Cu and"
    echo "         am_chipset_fire_pins with 0xC0u - name and mask PAIRED, so neither"
    echo "         caller can reach the other's bits"
    FAIL=1
fi

# --- (3) am_chipset_disk_sense: one site, in am_memory.c ---------------
r=$(refs am_chipset_disk_sense)
total=0
sites=""
where_ok=1
while IFS="$US" read -r rf rfn rk rcode; do
    [ -z "$rf" ] && continue
    total=$((total + rk))
    sites="$sites
           $rf in $rfn(): $(trim "$rcode")"
    if [ "$rf" != "src/machine/am_memory.c" ] || [ "$rfn" != "timed_byte_read" ]; then
        where_ok=0
    fi
done <<< "$r"
if [ "$total" -eq 1 ] && [ "$where_ok" -eq 1 ]; then
    echo "  [PASS] am_chipset_disk_sense is referenced from exactly ONE site, in"
    echo "         src/machine/am_memory.c's CIA read dispatch (timed_byte_read) - the"
    echo "         refresh runs before a guest read of CIA-A PRA and nowhere else"
    echo "         (ADR-0055 D5 (3), D3)"
else
    echo "  [FAIL] am_chipset_disk_sense has $total reference(s), not exactly one in"
    echo "         src/machine/am_memory.c's timed_byte_read:$sites"
    FAIL=1
fi

# --- (4) am_cia_port_a_pin: literal bits, no CIA-A bit 2-5 -------------
r=$(refs am_cia_port_a_pin)
bad=""
total=0
while IFS="$US" read -r rf rfn rk rcode; do
    [ -z "$rf" ] && continue
    total=$((total + rk))
    calls=$(printf '%s\n' "$rcode" | grep -oE 'am_cia_port_a_pin[[:space:]]*\([^()]*\)' || true)
    nc=$(printf '%s' "$calls" | grep -c . || true)
    if [ "$nc" -ne "$rk" ]; then
        bad="$bad
           $rf in $rfn(): a reference the check cannot read as a one-line call
           with plain arguments (fail-closed): $(trim "$rcode")"
        continue
    fi
    while read -r call; do
        [ -z "$call" ] && continue
        args=$(printf '%s' "$call" | sed -E 's/^[^(]*\((.*)\)$/\1/')
        bitarg=$(trim "${args##*,}")
        ciaarg=$(trim "${args%,*}")
        if ! printf '%s' "$bitarg" | grep -qE '^(0[xX][0-9A-Fa-f]+|[0-9]+)[uU]?$'; then
            bad="$bad
           $rf in $rfn(): bit argument '$bitarg' is not a literal: $call"
            continue
        fi
        v=$(( $(printf '%s' "$bitarg" | sed -E 's/[uU]$//') ))
        if [ "$v" -ge 2 ] && [ "$v" -le 5 ] \
                && ! printf '%s' "$ciaarg" | grep -qE '(^|[^A-Za-z0-9_])cia_b$'; then
            bad="$bad
           $rf in $rfn(): bit $v on '$ciaarg' - a CIA-A sense bit through the pin
           accessor, stale as of the last PRA read: $call"
        fi
    done <<< "$calls"
done <<< "$r"
if [ -z "$bad" ]; then
    echo "  [PASS] every am_cia_port_a_pin call ($total in scope) passes a literal bit, and"
    echo "         none reads bits 2-5 of anything but cia_b - no model code reads CIA-A's"
    echo "         sense lines through the pin accessor (ADR-0055 D5 (4), C-1)"
else
    echo "  [FAIL] am_cia_port_a_pin:$bad"
    echo "         ADR-0055 D5: literal bits only, and no CIA-A bit 2-5 in src/"
    FAIL=1
fi

# --- (5) R0570: am_chipset_disk_sense's XD branch and its default ------
ds=$(printf '%s\n' "$stream" | awk -F"$US" '$1 == "src/machine/am_chipset.c" && $2 == "am_chipset_disk_sense" { print $3 }' | grep -v '^[[:space:]]*$')
l_if=$(printf '%s\n' "$ds" | grep -nE '^#ifdef AM_EXT_DRIVES$' | head -1 | cut -d: -f1)
l_xd=$(printf '%s\n' "$ds" | grep -nE '^[[:space:]]*value = sense_bits;$' | head -1 | cut -d: -f1)
l_el=$(printf '%s\n' "$ds" | grep -nE '^#else$' | tail -1 | cut -d: -f1)
l_df=$(printf '%s\n' "$ds" | grep -nE '^[[:space:]]*value = sel0 \? \(uint8_t\)0x3Cu : sense_bits;$' | head -1 | cut -d: -f1)
l_en=$(printf '%s\n' "$ds" | grep -nE '^#endif$' | tail -1 | cut -d: -f1)
l_call=$(printf '%s\n' "$ds" | grep -nE '^[[:space:]]*return am_cia_port_a_input_bits\(&chipset->cia_a, 0x3Cu, value\);$' | head -1 | cut -d: -f1)
n_call=$(printf '%s\n' "$ds" | grep -cE 'am_cia_port_a_input_bits\(' || true)
n_xd=$(printf '%s\n' "$ds" | grep -cE 'value = sense_bits;' || true)
n_df=$(printf '%s\n' "$ds" | grep -cE 'value = sel0 \?' || true)
if [ -z "$l_if" ] && [ "$n_xd" -eq 0 ]; then
    if [ "$n_df" -eq 1 ] && [ "$n_call" -eq 1 ] && [ -n "$l_df" ] && [ -n "$l_call" ] && [ "$l_df" -lt "$l_call" ]; then
        echo "  [PASS] (5) am_chipset_disk_sense: the default form alone (no XD branch in this tree), the select applied, one call"
    else
        echo "  [FAIL] (5) am_chipset_disk_sense: the default form is not 'value = sel0 ? (uint8_t)0x3Cu : sense_bits;' before the one call"
        FAIL=1
    fi
elif [ -n "$l_if" ] && [ -n "$l_xd" ] && [ -n "$l_el" ] && [ -n "$l_df" ] && [ -n "$l_en" ] && [ -n "$l_call" ] \
        && [ "$l_if" -lt "$l_xd" ] && [ "$l_xd" -lt "$l_el" ] && [ "$l_el" -lt "$l_df" ] && [ "$l_df" -lt "$l_en" ] && [ "$l_en" -lt "$l_call" ] \
        && [ "$n_call" -eq 1 ] && [ "$n_xd" -eq 1 ] && [ "$n_df" -eq 1 ]; then
    echo "  [PASS] (5) am_chipset_disk_sense: under #ifdef AM_EXT_DRIVES the bus's composition taken as it comes"
    echo "         (value = sense_bits;), in its #else the select applied as before, then the ONE call with the"
    echo "         literal mask 0x3Cu (R0570, ADR-0091 D4.4, ADR-0055 A2)"
else
    echo "  [FAIL] (5) am_chipset_disk_sense's XD branch: #ifdef at '$l_if', value = sense_bits at '$l_xd' ($n_xd), #else at"
    echo "         '$l_el', the default form at '$l_df' ($n_df), #endif at '$l_en', the call at '$l_call' ($n_call) - want that order, one each"
    FAIL=1
fi

exit $FAIL
