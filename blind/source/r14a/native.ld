ENTRY(entry)
SECTIONS { . = 0x20001000; .text : { KEEP(*(.entry)) *(.text*) *(.command) *(.extra) *(.aux) *(.rodata*) } ASSERT(. <= 0x20001880,"native probe overflow") /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) *(.note*) } }
