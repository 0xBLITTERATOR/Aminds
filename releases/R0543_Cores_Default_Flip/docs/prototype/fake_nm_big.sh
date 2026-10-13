#!/usr/bin/env bash
aarch64-none-elf-nm "$@" | sed 's/000000000016acd0 B g_machine/0000000000800000 B g_machine/'
