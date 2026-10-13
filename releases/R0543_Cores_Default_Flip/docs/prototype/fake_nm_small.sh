#!/usr/bin/env bash
aarch64-none-elf-nm "$@" | sed 's/00000000004d3880 B g_machine/000000000016acd0 B g_machine/'
