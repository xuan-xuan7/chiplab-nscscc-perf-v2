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
  . = ALIGN(16);
  __heap_start = .;
  __heap_end = 0x1f900000;
  __stack_top = 0x1f9ff000;
  ASSERT(__bss_end <= 0x1f000000, "Static image/BSS exceeds 48 MiB limit")
  /DISCARD/ : { *(.eh_frame*) *(.note*) *(.comment*) }
}
