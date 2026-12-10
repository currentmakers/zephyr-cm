# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 CurrentMakers

# The Pico SDK's flash routines (flash_do_cmd, flash_range_erase, ...) must run
# from RAM while XIP is suspended. Zephyr's hal_rpi_pico links them into RW data
# (modules/hal_rpi_pico/timecritical.ld), which the RP2350 MPU table marks
# execute-never, so with CONFIG_ARM_MPU the first flash access (hwinfo's unique
# ID, LittleFS on /mcu) takes an instruction access fault. Put them in .ramfunc
# instead: Zephyr copies it to RAM at boot and gives it an executable MPU region.
zephyr_linker_sources_ifdef(CONFIG_PICOSDK_USE_FLASH RAMFUNC_SECTION time_critical_ramfunc.ld)

# The SDK also writes the boot ROM's XIP setup code into boot2_copyout, a .bss
# array, and calls it after every erase/program. .ramfunc is read-only, so that
# array goes to COLIBRI_RWX instead (colibri_rwx in the board devicetree): RAM
# outside every MPU region, writable and executable through the default memory
# map. The snippet comes before .bss in the link and claims the section first.
zephyr_linker_sources_ifdef(CONFIG_PICOSDK_USE_FLASH RAM_SECTIONS boot2_copyout_rwx.ld)

# flash.c also has static inline helpers (flash_enable_write, flash_wait_ready)
# that are called while XIP is off. Without inlining (CONFIG_DEBUG builds with
# -Og) they become functions in flash and the core stalls fetching them. A
# linker snippet cannot take them from .text, which comes first in the link,
# so relocate all of flash.c's code to SRAM. CODE_DATA_RELOCATION_SRAM gives
# that code an executable MPU region.
if(CONFIG_PICOSDK_USE_FLASH AND CONFIG_CODE_DATA_RELOCATION_SRAM)
  zephyr_code_relocate(
    FILES ${ZEPHYR_HAL_RPI_PICO_MODULE_DIR}/src/rp2_common/hardware_flash/flash.c
    LOCATION RAM_TEXT
  )
endif()
