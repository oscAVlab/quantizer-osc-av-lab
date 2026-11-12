OUTPUT_ARCH(mips)
ENTRY(_reset)
MEMORY {
  ebase (rx) : ORIGIN = 0x9D00A000, LENGTH = 0x1970
  reset (rx) : ORIGIN = 0x9D00B970, LENGTH = 0x90
  prog  (rx) : ORIGIN = 0x9D00BA00, LENGTH = 0x14000
  ram   (rw) : ORIGIN = 0xA0000000, LENGTH = 0x7000
}
SECTIONS {
  .gen_exc 0x9D00A180 : { KEEP(*(.gen_exc)) } > ebase
  .reset : { KEEP(*(.reset)) } > reset
  .text : { *(.text*) *(.rodata*) } > prog
  .bss (NOLOAD) : { _bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > ram
  .data : { *(.data*) *(.sdata*) } > ram
  /DISCARD/ : { *(.MIPS.abiflags) *(.reginfo) *(.pdr) *(.comment) *(.gnu.attributes) }
}
