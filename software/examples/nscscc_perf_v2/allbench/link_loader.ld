ENTRY(_start)
SECTIONS
{
  . = 0x1c000000;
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
  ASSERT(__bss_end <= 0x1c004000, "allbench loader exceeds 16 KiB slot")
  /DISCARD/ : { *(.eh_frame*) *(.note*) *(.comment*) }
}
