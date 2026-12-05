OUTPUT_FORMAT(pei-i386)
ENTRY(_start)
SECTIONS
{
  . = 0x100;
  .text : { *(.text) }
  /DISCARD/ : { *(.data) *(.bss) *(.rdata*) *(.idata*) *(.reloc*) }
}
