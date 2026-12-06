#!/usr/bin/env bash
# Start QEMU halted with a GDB server, then script GDB to:
#   1. stop at main and check the startup code initialised .data
#   2. break in SysTick_Handler (an ISR) and show the exception backtrace
#   3. check g_ticks advances by exactly one between two hits of the ISR
# Prints "GDB TEST PASS" on success (CTest matches on it).
set -euo pipefail
ELF="${1:-build/firmware.elf}"
PORT="${GDB_PORT:-1234}"
GDB="$(command -v gdb-multiarch || command -v arm-none-eabi-gdb)"

qemu-system-arm -machine netduinoplus2 -cpu cortex-m4 -nographic \
    -semihosting-config enable=on,target=native \
    -serial null -monitor none -kernel "$ELF" -S -gdb tcp::"$PORT" &
QPID=$!
CMDS="$(mktemp)"
trap 'kill $QPID 2>/dev/null || true; rm -f "$CMDS"' EXIT
sleep 1

# Quoted heredoc: GDB's $t0/$t1 convenience variables are passed through literally.
cat > "$CMDS" <<'GDB_EOF'
set pagination off
set confirm off
break main
continue
printf "initialized_global = 0x%08x\n", initialized_global
break SysTick_Handler
continue
bt
info registers pc sp lr xpsr
set $t0 = g_ticks
continue
set $t1 = g_ticks
printf "g_ticks: %u -> %u\n", $t0, $t1
if initialized_global == 0xcafef00d && $t1 == $t0 + 1
  printf "GDB TEST PASS\n"
else
  printf "GDB TEST FAIL\n"
end
kill
GDB_EOF

"$GDB" -q -batch -nx -ex "target remote :$PORT" -x "$CMDS" "$ELF"
