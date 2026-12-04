#!/usr/bin/env bash
# check_visible_area.sh - R0579 Gate 3 (specs/visible_area.txt 3, P1-P15). Model in force: Opus 5.5. Thin wrapper: usage [ROOT] | --selftest
exec python3 -I -B "$(dirname "${BASH_SOURCE[0]}")/check_visible_area.py" "$@"
