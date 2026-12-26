/* The core as one piece of memory from 0; src/inject.h puts it at its address in the game. */
ENTRY(core_hook)
PHDRS { all PT_LOAD FLAGS(7); dynamic PT_DYNAMIC; }
SECTIONS
{
    . = 0;
    .text : { *(.text .text.*) } :all
    .rodata : { *(.rodata .rodata.*) } :all
    .data : { *(.data .data.* .data.rel.ro .data.rel.ro.*) } :all
    .dynamic : { *(.dynamic) } :all :dynamic
    .dynsym : { *(.dynsym) } :all
    .dynstr : { *(.dynstr) } :all
    .hash : { *(.hash) } :all
    .rela.dyn : { *(.rela .rela.*) } :all
    .bss : { *(.bss .bss.* COMMON) } :all
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
