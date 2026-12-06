/*
 * GNU ld script for the STM32F405RG: 1 MB flash @ 0x08000000, 128 KB SRAM @ 0x20000000
 * (the 64 KB CCM RAM @ 0x10000000 is unused). Keil/armlink equivalent: keil/stm32f405.sct
 */
ENTRY(Reset_Handler)

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 1024K
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);   /* full-descending stack starts at the top of RAM */
_min_stack_size = 0x1000;              /* link fails if globals leave less than this     */

SECTIONS
{
  .isr_vector : {
    . = ALIGN(4);
    KEEP(*(.isr_vector))               /* must be first: the core fetches SP and PC from here */
  } > FLASH

  .text : {
    . = ALIGN(4);
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);
    _etext = .;
  } > FLASH

  _sidata = LOADADDR(.data);           /* where Reset_Handler copies .data from */

  .data : {
    . = ALIGN(4);
    _sdata = .;
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } > RAM AT > FLASH

  .bss (NOLOAD) : {
    . = ALIGN(4);
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    end = .;                           /* heap start for newlib's _sbrk (unused) */
  } > RAM

  ASSERT(_estack - _ebss >= _min_stack_size, "not enough RAM left for the stack")

  /DISCARD/ : { *(.ARM.exidx*) }
}
