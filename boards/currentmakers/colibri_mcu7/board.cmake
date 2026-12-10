# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 CurrentMakers

# SWD through a CMSIS-DAP probe: a hybridlink probe in CMSIS-DAP mode or the
# Raspberry Pi Debug Probe. pyOCD is first (the default runner) because stock
# OpenOCD 0.12, including the Zephyr SDK's, has no RP2350 target; only the
# Raspberry Pi fork does. Override the OpenOCD interface with
# -DRPI_PICO_DEBUG_ADAPTER=<interface>.
if("${RPI_PICO_DEBUG_ADAPTER}" STREQUAL "")
  set(RPI_PICO_DEBUG_ADAPTER "cmsis-dap")
endif()

board_runner_args(pyocd "--target=rp2350")
board_runner_args(openocd --cmd-pre-init "source [find interface/${RPI_PICO_DEBUG_ADAPTER}.cfg]")
board_runner_args(openocd --cmd-pre-init "source [find target/rp2350.cfg]")
board_runner_args(openocd --cmd-pre-init "set_adapter_speed_if_not_set 5000")
board_runner_args(probe-rs "--chip=RP235x")
board_runner_args(jlink "--device=RP2350_M33_0")
board_runner_args(uf2 "--board-id=RP2350")

include(${ZEPHYR_BASE}/boards/common/pyocd.board.cmake)
include(${ZEPHYR_BASE}/boards/common/openocd.board.cmake)
include(${ZEPHYR_BASE}/boards/common/probe-rs.board.cmake)
include(${ZEPHYR_BASE}/boards/common/jlink.board.cmake)
include(${ZEPHYR_BASE}/boards/common/uf2.board.cmake)
