# Copyright (c) 2026 CurrentMakers
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

# Colibri 8 rev B with U5 removed + Colibri Comm Ethernet rev A (finding F1).
if(NOT DEFINED SHIELD)
  set(SHIELD "colibri_carrier colibri_carrier_noflash colibri_comm_ethernet")
endif()

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(colibri_ethernet)

target_sources(app PRIVATE src/main.c src/w5500_shell.c)
