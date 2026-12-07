#!/usr/bin/env bash
# check_full_height.sh - R0581 Gate 3 (specs/full_height.txt revision 3, section 3.1's structural checks, Q1-Q12). Model in force: Opus 5.5. Thin wrapper:
# usage [ROOT] | --selftest
exec python3 -I -B "$(dirname "${BASH_SOURCE[0]}")/check_full_height.py" "$@"
