ENTRY(command_hook)
SECTIONS {
 . = 0xb950; .extra : { KEEP(*(.extra)) }
 ASSERT(. <= 0xba00,"extra overflow")
 . = 0xbc20; .aux : { KEEP(*(.aux)) }
 ASSERT(. <= 0xbe00,"aux overflow")
 . = 0xbe00; .command : { KEEP(*(.command)) *(.text*) *(.rodata*) }
 ASSERT(. <= 0xc000,"command overflow")
 /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) *(.note*) }
}
