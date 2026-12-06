#!/usr/bin/env bash
# Run firmware on an emulated STM32F405 (QEMU "netduinoplus2" machine) and print UART output.
set -euo pipefail
ELF="${1:-build/firmware.elf}"
exec qemu-system-arm -machine netduinoplus2 -cpu cortex-m4 -nographic \
    -semihosting-config enable=on,target=native \
    -serial stdio -monitor none -kernel "$ELF"
