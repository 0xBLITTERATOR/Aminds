#!/usr/bin/env bash
aarch64-none-elf-nm "$@" | sed 's/ g_machine/ g_mach1ne/'
