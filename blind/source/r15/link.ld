ENTRY(command_hook)
SECTIONS {
 . = 0xc000; .text : { *(.text*) *(.rodata*) }
 ASSERT(. <= 0xd800,"R15 extension overflow")
 /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) *(.note*) }
}
