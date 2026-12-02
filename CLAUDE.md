# zephyr-cm: Zephyr board support for CurrentMakers Colibri

Workspace-wide rules, direction and build commands are in the workspace's main CLAUDE.md
(`../colibri-manifest/CLAUDE.md`). This file covers only this repository.

This repository is a **Zephyr module** (`zephyr/module.yml`, module name `colibri`). It provides the board definitions
for the Colibri MCU modules and shield definitions for the Colibri carriers and add-on modules. It contains **no
application code**. The application is `../colibri-runtime`.

Planning, hardware facts and the hardware/board task list are in [`specifications/`](specifications/README.md).
**Read `specifications/hardware-reference.md` before changing any pin, devicetree node or chip-select setting.**
It was extracted from the KiCad netlists and is more reliable than the older DTS files, which describe Colibri 8
**rev A**.

## Layout

```
zephyr/module.yml                       module definition: board_root=., shield_root=., dts_root=., depends on ws2812b-pwm
dts/bindings/                           Colibri devicetree bindings (colibri,slot-control)
boards/currentmakers/colibri_mcu3/      MCU3 (STM32F405RG): deprecated reference port
boards/currentmakers/colibri_mcu6/      MCU6 (STM32H735RGV6): bring-up on Colibri 8 rev B
boards/currentmakers/streamline_*/      Streamline product line (a different form factor), unrelated drafts; not in scope
boards/shields/colibri_carrier/         Colibri 8 rev A carrier (TCA9548A mux, TCA6424A expander, flash, WS2812, EEPROMs)
                                        + colibri_carrier_noflash: TEMPORARY stackable modifier for rev B with U5 removed
                                          (/carrier on the module flash, 8 x 2 MiB partitions)
boards/shields/colibri_comm_ethernet/   Colibri Comm Ethernet rev A (W5500), stacks on the carrier shields
samples/ethernet/                       Ethernet + /carrier bring-up app for the bench (USB shell)
specifications/                         plans, hardware reference, findings, task list, bench tools
```

Board targets: `colibri_mcu3`, `colibri_mcu6` exist; `colibri_mcu2` and `colibri_mcu7/rp2350a/m33` are to come.

## MCU6 flashing and debugging

```bash
west flash -r stm32cubeprogrammer      # connect-under-reset (NRST is wired)
# live inspection without reset: OpenOCD hot attach (CubeProgrammer mode=HOTPLUG fails on the running H735)
openocd -f zephyr-cm/boards/currentmakers/colibri_mcu6/support/openocd.cfg
```

`power-supply = "smps-direct"` is write-once per power cycle. A wrong value locks the part out until
connect-under-reset.

## Extracting hardware facts

Pin data comes from the schematics, not from memory or the wiki:

```bash
kicad-cli sch export netlist --format kicadxml -o out.xml ~/dev/currentmakers/colibri_mcu2/colibri_mcu2.kicad_sch
```

In `~/dev/currentmakers/colibri_8/`:
- Rev B as manufactured is commit `78a1a61` ("Rev B is ready"). Export it with `git archive`.
- Rev C is the `rev-c` branch.

## Conventions

- Hardware model v2 boards (`board.yml`), vendor `currentmakers`. One directory per MCU module.
- Every MCU board must expose the **same Colibri connector labels**, so shields never reference SoC-specific nodes
  such as `&gpiob` or `&dma1`. Task T1.1 defines this contract.
- SoC-specific glue, such as WS2812 DMA/PIO, goes in per-board shield overlays:
  `boards/shields/<shield>/boards/<board>.overlay`.
- Carrier revisions are separate shield variants. Rev C behaviour never goes into the rev B shield.
- The TCA6424A uses a linear GPIO index in Zephyr: port pin `Pxy` is index `8*x + y`.
- Init priorities matter: I2C → TCA954x root → channels → TCA6424A → SPI → SPI-NOR. See `colibri_carrier.conf`, and
  don't reorder them casually.
- `wip-workspace-clone-0355bb4.patch` (untracked) holds the uncommitted MCU3/carrier tweaks of the former second
  clone of this repository, relative to `0355bb4`: I2C standard speed, `i2c-mux-idle-disconnect`, carrier flash at
  1 MHz. They differ from the tweaks in this working tree. Settle both in T0.3.
