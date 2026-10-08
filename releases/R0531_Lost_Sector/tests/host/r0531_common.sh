# R0531: shared by the Gate 3/4 scripts (sourced). Reads the ROM and the diskette IN PLACE; every scratch file is under a mktemp -d the caller removes.
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
DOCS="$REPO/releases/R0531_Lost_Sector/docs"
ROM="${R0531_ROM:-$HOME/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
FLOPPY="${R0531_FLOPPY_DIR:-$HOME/Amiga_Floppy}"
WB="$FLOPPY/Wb13_1.adf"
WB_SHA=921ccb7e662e0c28   # the first sixteen hex digits of the original's sha256 (the full value is checked against itself before and after)
fail=0
ok()  { echo "  [PASS] $1"; }
bad() { echo "  [FAIL] $1"; fail=1; }
adf() { python3 -B "$HERE/adf_tools.py" "$@"; }
# the END line of the census: field=value
endf() { sed -n 's/^END .*'"$2"'=\([0-9]*\).*/\1/p' "$1" | tail -1; }
have_inputs() { [ -f "$ROM" ] && [ -f "$WB" ]; }
min_disk() {   # <ss.txt> <out.adf>: a scratch copy of Wb13_1.adf with another startup-sequence (the original is only read)
    python3 -B "$DOCS/gate0_scratch/mkss.py" "$WB" "$2" "$DOCS/gate0_scratch/$1" >/dev/null
}
