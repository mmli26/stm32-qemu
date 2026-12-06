# STM32F4 Bare-Metal Firmware: GCC + Keil MDK, CMake, QEMU Simulation, CI

Bare-metal firmware for the **STM32F405** (Arm Cortex-M4), written from scratch with no
vendor HAL. It builds with **arm-none-eabi-GCC** and with **Keil MDK / Arm Compiler 6**,
uses one **CMake** project with presets for every configuration, and runs in QEMU's
`netduinoplus2` machine (an emulated STM32F405), so no physical board is needed.

A boot self-test, an interrupt-driven UART shell, fault reporting and GDB scripting are
all checked automatically in QEMU on every push.

## What it demonstrates

| Area | Where |
|---|---|
| **STM32 / Cortex-M4** | full 98-entry vector table, `.data`/`.bss` init, RCC + PLL clock tree (8 MHz HSE → 168 MHz, flash wait states), GPIO alternate functions, USART1 with RX interrupt, TIM2 periodic interrupt through the NVIC with priorities, SysTick, WFI sleep, fault handlers that decode `CFSR` and print the faulting PC |
| **GCC embedded toolchain** | `cmake/arm-none-eabi.cmake`, GNU ld script with a stack-size `ASSERT`, `--gc-sections`, newlib-nano, map file with cross-reference, `objcopy`/`size`, GDB against QEMU |
| **Keil MDK** | µVision project `keil/stm32_sim_firmware.uvprojx` (simulator and hardware targets), armlink scatter file `keil/stm32f405.sct`, `cmake/armclang.cmake` toolchain file, sources that compile with both compilers (`src/core/compiler.h`), automated consistency check (`scripts/keil_check.py`) |
| **CMake** | toolchain files for two compilers, `CMakePresets.json` (configure/build/test/workflow presets), options (`SIM_QEMU`, `SEMIHOSTING`, size budgets), per-source flags, host vs cross builds from one `CMakeLists.txt`, CTest for unit, QEMU and GDB tests, `run`/`debug`/`size` targets |
| **Testing** | host unit tests with ASan/UBSan; QEMU tests for boot, shell, timing and faults; GDB breakpoint-in-ISR test; flash/RAM budget; cppcheck |
| **CI / reproducibility** | GitHub Actions (host tests plus a matrix of 3 cross presets, with an optional self-hosted armclang job); Docker image |

## Layout
    src/startup.c        vector table + Reset_Handler (GCC and armclang paths)
    src/system.c         clock tree (PLL 168 MHz), peripheral clocks, fault enables
    src/linker.ld        GNU ld memory map             keil/stm32f405.sct  armlink equivalent
    src/uart.c           USART1: polled TX, RX interrupt -> ring buffer
    src/timer.c          TIM2 update interrupt (NVIC)
    src/systick.c        1 kHz SysTick, millis(), delay_ms()
    src/fault.c          HardFault/UsageFault/BusFault/MemManage reporting
    src/semihost.c       semihosting exit (sim) / system reset (hw)
    src/cli.c fmt.c ringbuf.c   portable modules, unit-tested on the host
    src/core/            compiler abstraction, Cortex-M4 core registers
    src/stm32f405.h board.h     peripheral registers, clock configuration
    tests/host/          unit tests (CTest)
    cmake/               arm-none-eabi.cmake, armclang.cmake
    keil/                µVision project + scatter file
    scripts/             run_qemu.sh, test.py, gdb_test.sh, check_size.py, keil_check.py
    docs/                Keil <-> GCC migration notes

## Build and run

    sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi cmake ninja-build \
                     qemu-system-arm gdb-multiarch cppcheck clang

    cmake --workflow --preset ci          # configure + build + all QEMU tests (GCC, Debug)

    cmake --preset gcc-sim-release && cmake --build --preset gcc-sim-release
    ctest --preset gcc-sim-release        # size budget, boot, shell, timing, fault, gdb
    cmake --build --preset gcc-sim-release --target run     # interactive shell (Ctrl-A X quits)

    cmake --preset host-tests && cmake --build --preset host-tests && ctest --preset host-tests

    docker build -t stm32-sim . && docker run --rm stm32-sim

| Preset | Compiler | Target | What runs |
|---|---|---|---|
| `gcc-sim-debug` / `gcc-sim-release` | arm-none-eabi-gcc | QEMU | build, size budget, 5 QEMU/GDB tests |
| `gcc-hw-release` | arm-none-eabi-gcc | real STM32F405 (PLL, no semihosting) | build, size budget |
| `armclang-sim` | Arm Compiler 6 (Keil) | QEMU | build + tests (needs a Keil/AC6 install) |
| `host-tests` | native gcc/clang | host | unit tests (ASan/UBSan), Keil project check |

### Keil MDK
Open `keil/stm32_sim_firmware.uvprojx` in µVision 5 (needs the `Keil.STM32F4xx_DFP` pack).
Pick a target: **stm32f405_sim** for QEMU, or **stm32f405_hw** to flash a board through
ST-Link. The same sources build with Arm Compiler 6 from the command line through CMake:
`cmake --preset armclang-sim -DARMCLANG_ROOT="C:/Keil_v5/ARM/ARMCLANG"`.
See [docs/keil_migration.md](docs/keil_migration.md) for the differences between the two toolchains.

## UART output

    BOOT OK
    DATA OK
    BSS OK
    TICK 1 ... TICK 5
    TIM2 OK
    DONE
    READY (type 'help')
    > info
    fw 1.1.0 toolchain=gcc target=qemu-netduinoplus2 sysclk=168000000
    > uptime
    uptime_ms=503 tim2_irqs=4 rx_dropped=0
    > poke 0x2001f000 0xdeadbeef
    ok
    > peek 0x2001f000
    0x2001f000: 0xdeadbeef
    > fault div0

    *** FAULT: UsageFault ***
    pc=0x080002c2 lr=0x080002b7 xpsr=0x21000000
    cfsr=0x02000000 hfsr=0x00000000
    cause: DIVBYZERO

## Results

All measured in this repo's CI environment (Ubuntu 24.04, GCC 13.2.1, QEMU 8.2.2):

| Preset | Flash | Static RAM | Tests |
|---|---|---|---|
| gcc-sim-debug (`-Og`) | 4872 B | 176 B | 6/6 pass |
| gcc-sim-release (`-Os`) | 4492 B | 176 B | 6/6 pass |
| gcc-hw-release (`-Os`, PLL code, no semihosting) | 4548 B | 176 B | build + size |
| host-tests | n/a | n/a | 4/4 pass (3 unit suites with 520 checks, plus the Keil check) |

Measured in QEMU, TIM2 fires at **10.05 Hz** against a 10 Hz target, timed against the host
wall clock (the `qemu_timing` test allows ±15%; QEMU's SysTick intermittently runs slow, so it is
only checked for liveness).

## Lessons learned (real bugs found while finishing this project)

1. **Wrong baud rate.** The first `uart_init` wrote `BRR = 0x0683` with the comment "~115200 baud
   @ 16 MHz". 0x683 = 1667 gives 16 MHz / 1667 ≈ **9600** baud. QEMU's UART ignores baud
   rate, so the simulator never shows this bug. It would only show as garbage on a real
   terminal. BRR is now computed from `PCLK2_HZ` and `UART_BAUD` (84 MHz / 115200 → 0x2D9).
2. **QEMU's timer runs at its own clock.** TIM2, configured for 10 Hz, fired at ~108 Hz. QEMU's
   `stm32f2xx-timer` model counts at a fixed 1 GHz and ignores the RCC prescalers. Found by
   cross-checking TIM2 against SysTick. Fixed with a simulator-only `TIM2CLK_HZ`. Because the
   16-bit prescaler (max 65535) would overflow at 1 GHz with a 10 kHz counter, the counter
   clock moved to 100 kHz. The `qemu_timing` test now guards the rate.
3. **GCC replaced the startup loops with memcpy/memset.** At `-Os`, `-ftree-loop-distribute-patterns`
   turned the `.data` copy and `.bss` zero loops into newlib calls. That added 470 B, made the
   release build *bigger* than debug, and ran library code before the C runtime was
   initialised. `startup.c` now builds with `-fno-tree-loop-distribute-patterns` (flash 4948 → 4468 B at the time; 4492 B now).
4. **Lost wake-up race.** "Check the RX buffer, then `wfi`" can sleep with a byte waiting if
   the interrupt lands between the check and the `wfi`. The main loop now masks IRQs around
   check+`wfi`: WFI still wakes on a pending interrupt, and the ISR runs on `cpsie i`.
5. **Unit tests caught a shell bug.** The tokenizer split on tabs, but the input filter had
   already dropped tabs as control characters, so `rec a\tb` became `rec ab`.
6. **The simulator is not the chip.** QEMU leaves RCC and GPIO unimplemented, so register
   reads return 0. The real-hardware PLL bring-up (`while (!(RCC_CR & PLLRDY))`) would spin
   forever in QEMU, so it is built only with `SIM_QEMU=OFF`. QEMU's USART also *drops* bytes
   received before `RE` is set, so `test.py` waits for `READY` before typing.
7. **GDB batch scripting.** Multi-line `if` blocks don't work through `-ex`. The GDB test now
   writes a command file and prints a PASS marker that CTest matches.

## Simulation limits
QEMU models the Cortex-M4 core, NVIC, SysTick, flash/SRAM, USART and TIM2-5. It does not
model RCC, GPIO, real baud rates or exact cycle timing. Real-hardware code paths (PLL,
GPIO alternate functions, BRR) are written to the reference manual (RM0090) and compiled
in CI (`gcc-hw-release`), but have not been run on silicon.

## Next steps
- Run `gcc-hw-release` / the `stm32f405_hw` Keil target on a board (e.g. Netduino Plus 2,
  or an STM32F4 board with an 8 MHz HSE) and check the UART at 115200 baud.
- Build in µVision with Arm Compiler 6 and compare the `.map` and code size against GCC
  (see the checklist in `docs/keil_migration.md`).
- Hard-float ABI (`-mfloat-abi=hard`, enable CP10/CP11 in `CPACR`) with lazy FPU stacking.
- DMA-driven UART TX; FreeRTOS port with the shell as a task; try Renode for wider peripheral coverage.
