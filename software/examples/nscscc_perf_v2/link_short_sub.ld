ENTRY(_start)
SECTIONS
{
  . = 0x1c010000;
  .text : {
    KEEP(*(.text.start))
    *(.text .text.*)
  }
  .rodata : ALIGN(16) {
    *(.rodata .rodata.* .srodata .srodata.*)
  }
  .data : ALIGN(16) {
    *(.data .data.* .sdata .sdata.* .got .got.*)
  }
  .bss (NOLOAD) : ALIGN(16) {
    __bss_start = .;
    *(.bss .bss.* .sbss .sbss.*)
    *(COMMON)
    . = ALIGN(16);
    __bss_end = .;
  }
  __stack_top = 0x1c20f000;
  ASSERT(__bss_end <= 0x1c1f8000, "BSS overlaps sub-payload stack")
  /DISCARD/ : { *(.eh_frame*) *(.note*) *(.comment*) }
}
