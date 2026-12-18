# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 CurrentMakers

# 480 kHz: the hybridlink probe (stlink mode) cannot reach the H735 at the default clock
# keep first
board_runner_args(stm32cubeprogrammer "--port=swd" "--reset-mode=hw" "--frequency=480")
board_runner_args(jlink "--device=STM32H735RG" "--speed=4000")
board_runner_args(openocd --target-handle=_CHIPNAME.cpu0)

# keep first
include(${ZEPHYR_BASE}/boards/common/stm32cubeprogrammer.board.cmake)
include(${ZEPHYR_BASE}/boards/common/openocd-stm32.board.cmake)
include(${ZEPHYR_BASE}/boards/common/jlink.board.cmake)
