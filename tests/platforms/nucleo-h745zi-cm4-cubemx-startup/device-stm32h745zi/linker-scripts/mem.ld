/*
 * DO NOT EDIT! Automatically generated from template file:
 * build-helper/templates/common/_micro-os-plus-iii/tests/platforms/nucleo-h745zi-cm4-cubemx-startup/device-stm32h745zi/linker-scripts/mem-liquid.ld
 */

MEMORY
{
    /* The Cortex-M4 image runs from the D2 domain SRAM (SRAM1-3) and from
       the second flash bank. */
    RAM (xrw)  : ORIGIN = 0x10000000, LENGTH = 288K
    FLASH (rx) : ORIGIN = 0x08100000, LENGTH = 1024K
}
