ENTRY(init16)
SECTIONS { . = 0xd200; .text : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes*) *(.comment*) } }
ASSERT(SIZEOF(.text) <= 0x600, "R16 flash overflow")
