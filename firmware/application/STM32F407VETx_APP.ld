MEMORY
{
  FLASH_APP  (rx)  : ORIGIN = 0x08020000, LENGTH = 384K
  RAM        (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .isr_vector :
  {
    KEEP(*(.isr_vector))
  } > FLASH_APP

  .text :
  {
    *(.text*)
    *(.rodata*)
  } > FLASH_APP

  .ARM.exidx :
  {
    *(.ARM.exidx*)
  } > FLASH_APP

  .data : AT(ADDR(.text) + SIZEOF(.text) + SIZEOF(.ARM.exidx))
  {
    _sidata = LOADADDR(.data);
    _sdata = .;
    *(.data*)
    _edata = .;
  } > RAM

  .bss :
  {
    _sbss = .;
    *(.bss*)
    *(COMMON)
    _ebss = .;
  } > RAM
}
