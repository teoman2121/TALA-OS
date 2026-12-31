/* ELF yerlesimi (tools/elf2efi.py): ilk sayfa PE basligina ayrilir, her bolum sayfa hizali */
ENTRY(_start)
PHDRS
{
  text PT_LOAD FLAGS(5);
  rodata PT_LOAD FLAGS(4);
  data PT_LOAD FLAGS(6);
  dynamic PT_DYNAMIC FLAGS(6);
}
SECTIONS
{
  . = 0x1000;
  .text : { *(.text.start) *(.text .text.*) } :text
  . = ALIGN(4096);
  .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } :rodata
  .dynsym : { *(.dynsym) } :rodata
  .dynstr : { *(.dynstr) } :rodata
  .hash : { *(.hash) } :rodata
  .gnu.hash : { *(.gnu.hash) } :rodata
  .rela.dyn : { *(.rela .rela.*) } :rodata
  .rel.dyn : { *(.rel .rel.*) } :rodata
  . = ALIGN(4096);
  .data : { *(.data.rel.ro .data.rel.ro.* .data .data.* .sdata .sdata.*) } :data
  .dynamic : { *(.dynamic) } :data :dynamic
  .got : { *(.got .got.*) } :data
  .bss : { *(.sbss .sbss.* .bss .bss.* COMMON) } :data
  . = ALIGN(4096);
  /DISCARD/ : { *(.comment) *(.note .note.*) *(.eh_frame .eh_frame_hdr) *(.ARM.exidx* .ARM.extab*) *(.interp) }
}
