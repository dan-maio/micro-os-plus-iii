/*
 * DO NOT EDIT! Automatically generated from template file:
 * build-helper/templates/common/_micro-os-plus-iii/tests/platforms/nucleo-h745zi-cm7-cubemx-startup/device-stm32h745zi/linker-scripts/mem-liquid.ld
 */

MEMORY
{
    /* The Cortex-M7 image runs from the AXI SRAM (D1 domain), as the
       other Cortex-M7 platform, and from the first flash bank; the second
       flash bank is used by the Cortex-M4 image. */
    RAM (xrw)  : ORIGIN = 0x24000000, LENGTH = 512K
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 1024K
}
