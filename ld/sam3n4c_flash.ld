/* ATSAM3N4C: 256 KiB flash @ 0x00400000, 24 KiB SRAM @ 0x20000000 */

MEMORY
{
    rom (rx)  : ORIGIN = 0x00400000, LENGTH = 256K
    ram (rwx) : ORIGIN = 0x20000000, LENGTH = 24K
}

ENTRY(Reset_Handler)

_estack = ORIGIN(ram) + LENGTH(ram);
_sstack = _estack - 0x1000;

SECTIONS
{
    .text :
    {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
        KEEP(*(.init))
        KEEP(*(.fini))
        . = ALIGN(4);
        _etext = .;
    } > rom

    .ARM.exidx : { *(.ARM.exidx* .gnu.linkonce.armexidx.*) } > rom

    .data : AT(_etext)
    {
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > ram

    .bss (NOLOAD) :
    {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > ram

    _end = .;
}
