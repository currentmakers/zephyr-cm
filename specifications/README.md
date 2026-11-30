# Colibri on Zephyr: specifications

Status date: 2026-11-29

## Goal

Make the Colibri hardware family first-class Zephyr targets so that `colibri-runtime`, and the larger
software planned after it, runs on:

| Module | MCU | Core | Flash / RAM | Ext. flash | Status in this repo |
|--------|-----|------|-------------|------------|---------------------|
| Colibri MCU2 rev C | STM32H562RGT6 | Cortex-M33 @ 250 MHz | 1 MB / 640 kB | 16 MB W25Q128 on the shared SPI bus | none (a Streamline H562 draft exists, but it is not Colibri) |
| Colibri MCU6 rev A | STM32H735RGV6 | Cortex-M7 @ 550 MHz | 1 MB / 564 kB | 16 MB W25Q128 on the shared SPI bus | none |
| Colibri MCU7 rev A | RP2350A | 2× Cortex-M33 @ 150 MHz | none / 520 kB | 16 MB W25Q128 on **QSPI (XIP boot flash)** | none |
| *Colibri MCU3 rev C* | *STM32F405RGT6* | *Cortex-M4 @ 168 MHz* | *1 MB / 192 kB* | *16 MB* | *working, deprecated* |

The modules are used on the **Colibri 8 rev B** carrier (7 I/O slots and 1 Communications slot), with the
**Colibri Comm Ethernet rev A** (W5500) as the first comm module.

## Documents

| File | Contents |
|------|----------|
| [hardware-reference.md](hardware-reference.md) | Pin-level facts extracted from the KiCad netlists: the MCU connector for all four modules, Colibri 8 rev B, the comm slot and the Ethernet module. |
| [findings-and-decisions.md](findings-and-decisions.md) | Hardware problems found during the review and the decisions that need an owner. **Read this first.** |
| [tasks.md](tasks.md) | Phased task list with IDs, dependencies and acceptance criteria. |
| [carrier-rev-c-validation.md](carrier-rev-c-validation.md) | What to measure and bodge on Colibri 8 rev B before spinning rev C, and the rev C change list that results. |

## Principles

1. **One connector contract, many boards.** Every MCU board exposes the same devicetree labels for the
   Colibri connector. Shields (carrier, comm modules) reference only those labels.
2. **Carrier and comm modules are separate shields**, stacked like
   `--shield "colibri_8 colibri_comm_ethernet"`.
3. **Prefer upstream Zephyr drivers.** Use out-of-tree drivers only where upstream has a gap. Today that is
   WS2812 PWM+DMA on STM32 and possibly SPI chip-select multiplexing.
4. **Every board has a build-only CI target and a hardware bring-up checklist.**
5. Board support lives in this repo. Runtime changes, such as the MPU code arena, USB stack and Modbus pins, live
   in `colibri-runtime`, but they are tracked here because the boards are useless without them.

## Sources

- KiCad schematics in the sibling repos, exported with `kicad-cli sch export netlist`. Colibri 8 uses commit
  `78a1a61` ("Rev B is ready"). The working-tree edits made after that commit only swap the USB-C connector part.
- BOMs in `<project>/rev_*/<project>-rev_*-bom.csv`.
- https://stm32world.com/wiki/Colibri and its sub-pages: form factor, EEPROM layout, module overviews.
- Zephyr v4.4.0 tree in `../colibri-zephyr/zephyr` and hal_stm32 / hal_rpi_pico in `../colibri-zephyr/modules/hal`.
