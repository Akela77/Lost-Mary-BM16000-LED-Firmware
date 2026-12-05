ENTRY(Reset_Handler)
MEMORY {
 FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 24K
 RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 3K
}
SECTIONS {
 .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
 .ramcode : { ramcode_start = .; *(.ramcode) . = ALIGN(4); ramcode_end = .; } > RAM AT > FLASH
 ramcode_load = LOADADDR(.ramcode);
 .data : { . = ALIGN(4); data_start = .; *(.data*) . = ALIGN(4); data_end = .; } > RAM AT > FLASH
 data_load = LOADADDR(.data);
 .bss (NOLOAD) : { . = ALIGN(4); bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > RAM
 /DISCARD/ : { *(.comment*) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
}
ASSERT(bss_end <= 0x20000400, "HAL globals overlap diagnostic RAM")
