/*
 * ARM semihosting: lets firmware talk to a debugger/emulator through `bkpt 0xAB`.
 * Used to end a QEMU run with an exit code the test harness can check.
 * On a board with no debugger attached, bkpt escalates to HardFault, so hardware
 * builds compile it out (CONFIG_SEMIHOSTING=0) and reset instead.
 */
#pragma once
#include "core/compiler.h"

NORETURN void semihost_exit(int code);
