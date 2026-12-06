# Keil MDK <-> GCC/CMake: how this project supports both

The firmware builds with **arm-none-eabi-GCC + GNU ld** (the CMake default) and with
**Arm Compiler 6 (armclang + armlink)**, the compiler in Keil MDK. You can drive the
Keil toolchain from the µVision project (`keil/stm32_sim_firmware.uvprojx`) or from
CMake (`cmake/armclang.cmake`, preset `armclang-sim`).

## Side-by-side

| Area | GCC / CMake | Keil MDK / Arm Compiler 6 | In this repo |
|---|---|---|---|
| Project file | `CMakeLists.txt` + toolchain file | `.uvprojx` (+ per-user `.uvoptx`) | both, sources kept in sync by `scripts/keil_check.py` |
| Compiler detection | `__GNUC__` | `__ARMCC_VERSION >= 6000000` (also defines `__GNUC__`!) | `src/core/compiler.h` tests armclang first |
| Memory layout | GNU ld script `src/linker.ld` | scatter file `keil/stm32f405.sct` (preprocessed via `#! armclang -E`) | same map, checked by script |
| Vector table placement | `KEEP(*(.isr_vector))` first in FLASH | `*(RESET, +First)` | `VECTOR_SECTION` macro picks the name |
| Initial stack pointer | `_estack` from the ld script | `Image$$ARM_LIB_STACK$$ZI$$Limit` from the `ARM_LIB_STACK` region | `INITIAL_SP` macro |
| `.data` copy / `.bss` zero | hand-written loops in `Reset_Handler` | `__main` → `__scatterload` (C library) | `#if` in `Reset_Handler` |
| Keeping library init code reachable | n/a | `*(InRoot$$Sections)` in the root region | scatter file |
| Unused-code removal | `-ffunction-sections -fdata-sections -Wl,--gc-sections` | armlink removes unused sections by default | `--info=unused` lists them |
| Attributes | `__attribute__((weak, alias, section, naked))` | same GNU syntax in AC6 (CMSIS: `__WEAK`, `__USED`) | `WEAK`, `ALIAS()`, `NAKED`, … macros |
| Inline asm | GCC extended asm | same in AC6 (AC5 `__asm {}` is **not** supported) | `cpu_wfi()`, fault trampolines |
| Semihosting | `--specs=nosys.specs`, `bkpt 0xAB` | on by default in the C library; `__use_no_semihosting` turns it off | hardware build emits `__use_no_semihosting` |
| Binary output | `objcopy -O binary` | `fromelf --bin` | CMake post-build / µVision "After Build" |
| Map file | `-Wl,-Map=…,--cref` | `--map --list=… --info=sizes,totals` | both |
| Size report | `arm-none-eabi-size` | `fromelf -z` / armlink `--info=totals` | `scripts/check_size.py` reads either ELF |
| Debug | GDB + QEMU gdbstub / OpenOCD | µVision debugger + ST-Link/ULINK | `scripts/gdb_test.sh` |
| Optimisation flags | `-Og` / `-Os` | `-O1` / `-Oz` (`-Og` is not supported in all AC6 versions) | toolchain files |

## µVision project
- Two targets: **stm32f405_sim** (`CONFIG_SIM_QEMU=1 CONFIG_SEMIHOSTING=1`) and
  **stm32f405_hw** (`CONFIG_SIM_QEMU=0 CONFIG_SEMIHOSTING=0`, PLL to 168 MHz, ST-Link flash driver).
- Device `STM32F405RGTx` from the `Keil.STM32F4xx_DFP` pack. It uses no RTE components: the
  project ships its own startup code (`startup.c`), so the pack's `startup_stm32f405xx.s`
  and `system_stm32f4xx.c` are not needed.
- Linker: "Use Memory Layout from Target Dialog" is **off**, and the scatter file is used instead.
- After Build: `fromelf --bin` writes `Objects/<target>/firmware.bin`, which you can run in QEMU:
  `qemu-system-arm -M netduinoplus2 -nographic -semihosting-config enable=on,target=native -kernel Objects/sim/firmware.axf`

## What is verified without Keil (`scripts/keil_check.py`, runs in CI)
1. The `.uvprojx` parses, both targets use AC6 and the scatter file, every referenced file
   exists, and the C source list matches the CMake `firmware` target.
2. The scatter file's regions match `src/linker.ld` exactly: flash, SRAM, a contiguous
   RW/ZI + heap + stack layout, and a stack at least as large as the ld script's minimum.
3. The armclang code path compiles with `-Werror` for both targets using clang with
   `-D__ARMCC_VERSION` (armclang is clang-based, so the front end is the same). The objects have a
   98-entry `RESET` section, reference `__main` and `Image$$ARM_LIB_STACK$$ZI$$Limit`, and,
   for the hardware target, contain no semihosting `bkpt`.

**Not yet verified:** an actual armlink link and a run of the Keil binary. armlink and the
Arm C library are proprietary and Windows/licence-bound. Steps 1-3 catch the common
breakages (renamed files, a drifting memory map, GCC-only constructs), not armlink-specific
link errors.

## Checklist when building in µVision for the first time
1. Install the `Keil.STM32F4xx_DFP` pack, open the project, select a target, press F7.
2. Compare `Listings/<target>/firmware.map` (`Image component sizes`, `Total ROM size`)
   with `build/gcc-sim-release/firmware.map` and `check_size.py`. Record both sizes in the README.
3. Run `Objects/sim/firmware.axf` in QEMU with `scripts/test.py Objects/sim/firmware.axf`.
   The tests are toolchain-independent, and the `info` command reports `toolchain=armclang`.
4. Flash `stm32f405_hw` with ST-Link and open a terminal at 115200 8N1 on PA9/PA10.
