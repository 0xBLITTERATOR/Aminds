#!/usr/bin/env bash
# check_presented_area.sh - R0550 Gate 3 (specs/presented_area.md 2, P1-P11). Model in force: Sonnet 5.5. Thin wrapper: usage [ROOT] | --selftest
exec python3 -I -B "$(dirname "${BASH_SOURCE[0]}")/check_presented_area.py" "$@"
