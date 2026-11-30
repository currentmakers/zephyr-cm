# zephyr-cm: Zephyr board support for CurrentMakers Colibri

This repository is a **Zephyr module** (`zephyr/module.yml`, module name `colibri`).
It provides the board definitions for the Colibri MCU modules and shield definitions
for the Colibri carriers and add-on modules. It contains no application code. The
application is `colibri-runtime`, a sibling repository.

Planning, hardware facts and the task list are in [`specifications/`](specifications/README.md).
**Read `specifications/hardware-reference.md` before changing any pin, devicetree node or
chip-select setting.** It was extracted from the KiCad netlists and is more reliable than
the existing DTS files, which describe Colibri 8 **rev A**.

## Direction (as of 2026-11-29)

- **Colibri MCU3 (STM32F405) is deprecated** because it does not have enough RAM/flash headroom for later software.
  Keep it building as the reference port, but don't add new features to it.
- Target MCU modules: **MCU2 (STM32H562RGT6)**, **MCU6 (STM32H735RGV6)** and **MCU7 (RP2350A)**.
- Target carrier: **Colibri 8 rev B**, which has 7 I/O slots and **1 dedicated Communications slot**.
  **All software is developed and tested on rev B** until rev C boards exist. Rev C is a schematic only (branch `rev-c` in
  `colibri_8`, see `specifications/hardware-reference.md` §3a). Its chip-select, watchdog-enable and slot-power changes
  are not compatible with rev B, so keep rev C behaviour in a separate shield variant and never fold it into the rev B shield.
- First comm module: **Colibri Comm Ethernet rev A (WIZnet W5500 over SPI)**.

## Layout

```
zephyr/module.yml                       module definition: board_root=., shield_root=., depends on ws2812b-pwm
boards/currentmakers/colibri_mcu3/      MCU3 (STM32F405RG): the only working Colibri board today
boards/currentmakers/streamline_*/      Streamline product line (a different form factor), unrelated drafts; not in scope
boards/shields/colibri_carrier/         Colibri 8 rev A carrier (TCA9548A mux, TCA6424A expander, flash, WS2812, EEPROMs)
specifications/                         plans, hardware reference, findings, task list
```

## Related repositories (siblings in ~/dev/currentmakers)

| Path | What |
|------|------|
| `colibri-runtime/` | The application: Lua, slot drivers loaded from I/O-module EEPROM (PIC code run from an SRAM "code arena"), Modbus, MCUmgr. Its `west.yml` is the workspace manifest (Zephyr **v4.4.0**). |
| `colibri-zephyr/` | West workspace (`.west/config` → manifest `colibri-runtime`). Uses Zephyr SDK 1.0.1. **Its `zephyr-cm/` is a separate clone of this repo, not a symlink.** |
| `zephyr-ws2812b-pwm/` | Our out-of-tree WS2812 PWM+DMA led-strip driver. It has an STM32-only backend. |
| `colibri_mcu2/`, `colibri_mcu3/`, `colibri_mcu6/`, `colibri_mcu7/` | KiCad hardware projects. `rev_*/` holds schematics PDF, BOM and gerbers. |
| `colibri_8/` | Colibri 8 carrier KiCad project (rev A, rev B). |
| `colibri_comm_ethernet/` | W5500 comm module KiCad project. Other comm modules: `colibri_comm_rs485/`, `_lora/`, `_wifi/`. |
| `colibri-sdk/`, `colibri-drivers/` | I/O module driver SDK and the EEPROM layout header (`colibri-io-eeprom.h`). |

Public docs: https://stm32world.com/wiki/Colibri (with Colibri_MCU2/3/6/7, Colibri_8, Colibri_EEPROM_Layout,
Colibri_Form_Factor) and https://currentmakers.com/products/colibri. The wiki has **no pin tables**. Use the
netlists (see below) instead.

## Building

From the west workspace:

```bash
cd ~/dev/currentmakers/colibri-zephyr
source .venv/bin/activate
west build -b colibri_mcu3 --shield colibri_carrier colibri-runtime -p
```

MCU6 bring-up (the board exists only in this repo, so `BOARD_ROOT` picks it up; flashing uses connect-under-reset):

```bash
west build -p -b colibri_mcu6 zephyr/samples/basic/blinky -- -DBOARD_ROOT=$HOME/dev/currentmakers/zephyr-cm
west flash -r stm32cubeprogrammer
# live inspection without reset: OpenOCD hot attach (CubeProgrammer mode=HOTPLUG fails on the running H735)
openocd -f $HOME/dev/currentmakers/zephyr-cm/boards/currentmakers/colibri_mcu6/support/openocd.cfg
```

Bench image (Zephyr shell over USB CDC-ACM on the carrier's USB-C, with i2c/gpio/flash/spi shells), and a helper
that sends shell commands non-interactively:

```bash
west build -p -b colibri_mcu6 zephyr/samples/subsys/shell/shell_module -- -DBOARD_ROOT=$HOME/dev/currentmakers/zephyr-cm \
  -DEXTRA_CONF_FILE="overlay-usb.conf;$HOME/dev/currentmakers/zephyr-cm/specifications/tools/bench-shell.conf" \
  -DDTC_OVERLAY_FILE=usb.overlay
python3 $HOME/dev/currentmakers/zephyr-cm/specifications/tools/zshell.py "device list" "i2c scan i2c@40005400"
```

USB is the bench console only for now; it will be repurposed later (MCUmgr etc.). A udev rule
(`/etc/udev/rules.d/70-zephyr-cdc.rules`, VID 0x2fe3 → plugdev) gives non-root access.

The `.venv` was rebuilt on Python 3.14 on 2026-11-29. The old 3.12 venv is kept as `.venv-py312`. `python3.14-venv`
(ensurepip) is not installed, so the venv was created with `--without-pip`. Install into it with
`python3 -m pip --python .venv/bin/python install …`.

The workspace builds its own `colibri-zephyr/zephyr-cm` checkout. To build against **this** working copy, either
symlink it in, as is already done for `colibri-runtime`, or push first. Task T0.2 in `specifications/tasks.md` covers this.

Board targets once they exist: `colibri_mcu2`, `colibri_mcu6`, `colibri_mcu7/rp2350a/m33`.

## Extracting hardware facts

Pin data comes from the schematics, not from memory or the wiki:

```bash
kicad-cli sch export netlist --format kicadxml -o out.xml ../colibri_mcu2/colibri_mcu2.kicad_sch
```

`colibri_8/` has uncommitted schematic edits after rev B. To see what was manufactured, export from the
`78a1a61` ("Rev B is ready") commit using `git archive`.

## Conventions

- Hardware model v2 boards (`board.yml`), vendor `currentmakers`. One directory per MCU module.
- Every MCU board must expose the **same Colibri connector labels** so shields never reference SoC-specific
  nodes such as `&gpiob` or `&dma1`. Task T1.1 defines this contract. SoC-specific glue, such as WS2812 DMA/PIO,
  goes in per-board shield overlays: `boards/shields/<shield>/boards/<board>.overlay`.
- The TCA6424A uses a linear GPIO index in Zephyr: port pin `Pxy` is index `8*x + y`.
- Init priorities matter: I2C → TCA954x root → channels → TCA6424A → SPI → SPI-NOR. See
  `colibri_carrier.conf`, and don't reorder them casually.
- License header: `SPDX-License-Identifier: Apache-2.0`, Copyright CurrentMakers.
- Don't commit unless asked. The user often has uncommitted hardware-tuning changes in the tree.
