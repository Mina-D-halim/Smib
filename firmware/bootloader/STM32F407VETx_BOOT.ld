MEMORY
{
  FLASH_BOOT (rx)  : ORIGIN = 0x08000000, LENGTH = 64K
  FLASH_CFG  (rx)  : ORIGIN = 0x08010000, LENGTH = 64K
  FLASH_APP  (rx)  : ORIGIN = 0x08020000, LENGTH = 384K
  TRACE      (rwx) : ORIGIN = 0x20000000, LENGTH = 0x100
  RAM        (rwx) : ORIGIN = 0x20000100, LENGTH = 128K - 0x100
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .isr_vector :
  {
    KEEP(*(.isr_vector))
  } > FLASH_BOOT

  .text :
  {
    *(.text*)
    *(.rodata*)
    KEEP(*(.init))
    KEEP(*(.fini))
  } > FLASH_BOOT

  .ARM.exidx :
  {
    *(.ARM.exidx*)
  } > FLASH_BOOT

  .boot_trace 0x20000000 (NOLOAD) :
  {
    . = ALIGN(4);
    KEEP(*(.boot_trace))
    . = ALIGN(4);
  } > TRACE

  .data :
  {
    _sidata = LOADADDR(.data);
    _sdata = .;
    *(.data*)
    _edata = .;
  } > RAM AT> FLASH_BOOT

  .bss :
  {
    _sbss = .;
    *(.bss*)
    *(COMMON)
    _ebss = .;
  } > RAM

  . = ALIGN(4);
  _end = .;
}
