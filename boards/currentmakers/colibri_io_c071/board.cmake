# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 CurrentMakers

# SWD is on slot pins 22 (SWCLK) and 32 (SWDIO): reachable on the test rig,
# not on Colibri 8. NRST (PF2) is the slot ~RESET (pin 52).

# keep first
board_runner_args(stm32cubeprogrammer "--port=swd" "--reset-mode=hw")
board_runner_args(pyocd "--target=stm32c071kbtx")
board_runner_args(jlink "--device=STM32C071KB" "--speed=4000")

# keep first
include(${ZEPHYR_BASE}/boards/common/stm32cubeprogrammer.board.cmake)
include(${ZEPHYR_BASE}/boards/common/openocd-stm32.board.cmake)
include(${ZEPHYR_BASE}/boards/common/pyocd.board.cmake)
include(${ZEPHYR_BASE}/boards/common/jlink.board.cmake)
