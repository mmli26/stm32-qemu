/*
 * Toolchain abstraction: lets the same sources build with
 *   - arm-none-eabi-gcc (GNU ld, linker.ld)          -> CMake default
 *   - Arm Compiler 6 / armclang (armlink, .sct file) -> Keil MDK (uVision) or cmake/armclang.cmake
 *
 * armclang defines __ARMCC_VERSION (>= 6000000) and also __GNUC__, so test it first.
 * Arm Compiler 5 (armcc, pre-LLVM) is not supported: it has no GNU inline asm.
 */
#pragma once

#if defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6000000)
#  define TOOLCHAIN_ARMCLANG 1
#  define TOOLCHAIN_NAME     "armclang"
#elif defined(__GNUC__)
#  define TOOLCHAIN_GCC      1
#  define TOOLCHAIN_NAME     "gcc"
#else
#  error "Unsupported compiler: use arm-none-eabi-gcc or Arm Compiler 6 (Keil MDK)"
#endif

/* Both compilers accept GNU attribute syntax; Keil's CMSIS spells these __WEAK, __USED, ... */
#define WEAK          __attribute__((weak))
#define ALIAS(f)      __attribute__((weak, alias(#f)))
#define USED          __attribute__((used))
#define NAKED         __attribute__((naked))
#define NORETURN      __attribute__((noreturn))
#define SECTION(s)    __attribute__((section(s)))
#define ALIGNED(n)    __attribute__((aligned(n)))

/* The vector table must be placed first in flash.
 * GNU ld:  KEEP(*(.isr_vector)) at the start of FLASH in linker.ld
 * armlink: *(RESET, +First) in keil/stm32f405.sct (Keil's convention for startup files) */
#if defined(TOOLCHAIN_ARMCLANG)
#  define VECTOR_SECTION SECTION("RESET")
#else
#  define VECTOR_SECTION SECTION(".isr_vector")
#endif

/* Core intrinsics (subset of CMSIS cmsis_gcc.h / cmsis_armclang.h). */
static inline void cpu_wfi(void)          { __asm__ volatile ("wfi" ::: "memory"); }
static inline void cpu_dsb(void)          { __asm__ volatile ("dsb 0xF" ::: "memory"); }
static inline void cpu_isb(void)          { __asm__ volatile ("isb 0xF" ::: "memory"); }
static inline void cpu_irq_enable(void)   { __asm__ volatile ("cpsie i" ::: "memory"); }
static inline void cpu_irq_disable(void)  { __asm__ volatile ("cpsid i" ::: "memory"); }
