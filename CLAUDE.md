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
dts/bindings/                           Colibri devicetree bindings (colibri,slot-control, colibri,status-leds)
boards/currentmakers/colibri_mcu2/      MCU2 (STM32H562RGT6): builds (2026-12-18), not yet run on hardware
boards/currentmakers/colibri_mcu6/      MCU6 (STM32H735RGV6): bring-up on Colibri 8 rev B
boards/currentmakers/colibri_mcu7/      MCU7 (RP2350A, Cortex-M33): target colibri_mcu7/rp2350a/m33, runs on Colibri 8 rev B (2026-12-10)
boards/currentmakers/colibri_io_c071/   the STM32C071 co-processors of I/O modules: colibri_dii, colibri_diu, colibri_pid1,
                                        colibri_rs485u (2026-12-18, build only); firmware in colibri-drivers/firmware/
boards/currentmakers/streamline_*/      Streamline product line (a different form factor), unrelated drafts; not in scope
boards/shields/colibri_carrier/         Colibri 8 rev B carrier (TCA9548A mux, TCA6424A expander, flash, WS2812, EEPROMs)
                                        SoC-independent; LED_STATUS driver per board in boards/colibri_carrier/<board>.*
                                        + colibri_carrier_noflash: TEMPORARY stackable modifier for rev B with U5 removed
                                          (/carrier on the module flash, 8 x 2 MiB partitions)
boards/shields/colibri_comm_ethernet/   Colibri Comm Ethernet rev A (W5500), stacks on the carrier shields
samples/ethernet/                       Ethernet + /carrier bring-up app for the bench (USB shell)
specifications/                         plans, hardware reference, findings, task list, bench tools
```

Board targets: `colibri_mcu2`, `colibri_mcu6` and `colibri_mcu7/rp2350a/m33`. I/O-module co-processors: `colibri_dii`, `colibri_diu`, `colibri_pid1`,
`colibri_rs485u`.

Board files that Zephyr matches by name (app `boards/`, shield `boards/<shield>/`) use the full qualified name for
MCU7: `colibri_mcu7_rp2350a_m33.overlay` / `.conf`. Plain `colibri_mcu7.*` is not picked up.

## MCU6 flashing and debugging

```bash
west flash -r stm32cubeprogrammer      # connect-under-reset (NRST is wired)
# live inspection without reset: OpenOCD hot attach (CubeProgrammer mode=HOTPLUG fails on the running H735)
openocd -f zephyr-cm/boards/currentmakers/colibri_mcu6/support/openocd.cfg
```

The runner uses SWD at 480 kHz (`board.cmake`): through the hybridlink probe in stlink mode the H735 does not answer
at the default clock ("Unable to get core ID", 2026-12-18).

## MCU7 flashing

`west flash` uses **pyOCD** (`--target=rp2350`) through any CMSIS-DAP probe. On the bench that is the Jolt Connect
with hybridlink firmware (converted 2026-12-10), switched with `hybridlink set-type dap` for MCU7 and
`hybridlink set-type stlink` for MCU6. Stock OpenOCD 0.12, including the Zephyr SDK's, has no RP2350 target (only the
Raspberry Pi fork does), so the openocd runner is a fallback for that fork. The probe's virtual COM port is the J2
console (UART0, 921600) in both probe modes.

Recovery when flashing fails with a FAULT ACK at 0x10000000: a firmware that hung inside a flash command leaves the
QSPI controller (QMI) in direct mode and busy, so XIP reads fault, and neither a core reset nor RUN clears it before
the old image hangs again. Halt it, pulse the XIP domain reset in the PSM, reset the core to clear its MPU, then load:

```bash
pyocd commander -t rp2350 -O connect_mode=attach -c halt -c "write32 0x40018004 0x00100000" \
  -c "write32 0x40018004 0" -c "reset halt" -c "load build/zephyr/zephyr.hex"
```

A fresh module may hold old data in the settings partitions: NVS then fails with -45 (EDEADLK). Erase them with
`pyocd erase -t rp2350 --sector 0x10fe0000+0x20000` (and `0x109e0000+0x20000` with colibri_carrier_noflash).

Without a probe: the build also writes `zephyr.uf2`. Hold BOOT0 (SW3 on the carrier: it pulls QSPI_SS low through Q1,
i.e. BOOTSEL) while resetting, and the RP2350 boot ROM appears as a USB drive. Not on MCU7 rev A: its USB pair is
swapped. There is no SWO.

## Extracting hardware facts

Pin data comes from the schematics, not from memory or the wiki:

```bash
kicad-cli sch export netlist --format kicadxml -o out.xml ~/dev/currentmakers/colibri_mcu2/colibri_mcu2.kicad_sch
```

In `~/dev/currentmakers/colibri_8/`:
- Rev B as manufactured is commit `78a1a61` ("Rev B is ready"). Export it with `git archive`.
- Rev C is in progress on `master`. It is not tagged (the 2026-12-08 tag was removed on 2026-12-10 because of changes
  before the order, including the new Comm slot pinout) and not built yet.

## Conventions

- Hardware model v2 boards (`board.yml`), vendor `currentmakers`. One directory per MCU module.
- Every MCU board must expose the **same Colibri connector labels**, so shields never reference SoC-specific nodes
  such as `&gpiob` or `&dma1`. Task T1.1 defines this contract. Today: `colibri_i2c` (carrier I2C), `colibri_spi`
  (shared SPI), and the `mcu_connector` gpio-nexus: 1-4 AUX1-4, 5 ~IO_RST, 6 ~SPICS1, 7 ~SPICS2, 8 the module's own
  SPI chip select (spi cs-gpios index 0; the on-module flash on MCU2/MCU6, a not-connected pin on MCU7).
- Static buffers that should go in DTCM use `COLIBRI_FAST_BSS` / `COLIBRI_FAST_NOINIT` (colibri-runtime
  `include/colibri/memory.h`), never `__dtcm_*` directly: the RP2350 has no DTCM, and the linker would put them in flash.
- SoC-specific glue, such as WS2812 DMA/PIO, goes in per-board shield overlays:
  `boards/shields/<dir>/boards/<shield>/<board>.overlay` (and `.conf`). Not `boards/<board>.overlay`: that one is
  applied once for every shield in the directory, so colibri_carrier_noflash would apply it a second time.
- One carrier revision at a time. `colibri_carrier` describes rev B until rev C boards arrive; then it is changed to rev C
  in place, and rev B is dropped (decided 2026-12-18). No rev C changes before the hardware is here.
- The TCA6424A uses a linear GPIO index in Zephyr: port pin `Pxy` is index `8*x + y`.
- Init priorities matter: I2C → TCA954x root → channels → TCA6424A → SPI → SPI-NOR. See `colibri_carrier.conf`, and
  don't reorder them casually.
