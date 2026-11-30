# Task list

Status legend: `[ ]` todo, `[~]` in progress, `[x]` done, `[!]` blocked.
Each task has an **ID**, its **dependencies**, and the **done-when** criterion that closes it.
Repo tags: *(cm)* = this repo, *(rt)* = colibri-runtime, *(ws)* = zephyr-ws2812b-pwm, *(hw)* = hardware.

Suggested order: Phase 0 → Phase 1 → MCU2 (Phase 2a) → carrier rev B (Phase 3) → Ethernet (Phase 4) →
MCU6 and MCU7 (Phases 2b and 2c) in parallel → runtime (Phase 5) → CI and updates (Phase 6).
MCU2 goes first because it is pin-compatible with MCU3, so only the SoC changes, and because it is ARMv8-M like
MCU7, so it surfaces the MPU work early.

---

## Phase 0: Ground work and decisions

- [ ] **T0.1 Decide D1–D3 and answer Q1–Q5** (see findings-and-decisions.md). *(hw)*
  Done when: the decisions are written into findings-and-decisions.md.
- [~] **T0.2 Development workflow.** *(cm)* Make `colibri-zephyr/zephyr-cm` a symlink to this checkout, or document
  `west build … -- -DZEPHYR_EXTRA_MODULES=…`, so local board edits are what gets built.
  Done when: CLAUDE.md shows one command that builds the runtime against this working copy.
  Interim (2026-11-29): `-DBOARD_ROOT=~/dev/currentmakers/zephyr-cm` works for boards that exist only here
  (colibri_mcu6). It does not override boards or shields that also exist in the workspace clone.
- [ ] **T0.3 Baseline.** *(cm, rt)* Commit or park the current uncommitted MCU3/carrier tweaks (I2C fast mode,
  8 MHz carrier flash, CS settle delay). Record a known-good build of `colibri_mcu3 + colibri_carrier`, with its
  flash/RAM usage, as the reference.
  Done when: a tagged commit exists and the reference footprint is in this file's appendix.
- [ ] **T0.4 Repo hygiene.** *(cm)* Move the Streamline drafts out (or into a clearly separate `boards/currentmakers/streamline/`),
  stop tracking `.idea/` (it is gitignored but committed), and fix the `stm32c562xx` typo in the Streamline H562 `board.yml`.
  Done when: `boards/currentmakers/` contains only buildable boards.

## Phase 1: Common Colibri connector contract

- [ ] **T1.1 Define the connector DT contract.** *(cm)* Write
  `boards/currentmakers/common/colibri-connector.md` and a binding, for example `currentmakers,colibri-connector`, that
  every MCU board must provide:
  - Node labels: `colibri_spi`, `colibri_i2c`, `colibri_uart_comm` (USART1 pins), `colibri_uart_debug` (USART2 pins),
    `colibri_usb`, `colibri_mcu_flash` (or the partition), and `colibri_led_status`, the board-specific WS2812 controller
    node that the shield fills in.
  - A `gpio-nexus` `colibri_connector` with fixed indices: AUX1–4, ~IO_RESET, ~SPICS1, ~SPICS2,
    SLOT_AVAIL0–4, ~COMM_INT alias.
  - Aliases: `led0`/`led1` (dual LED), `storage-mcu-partition`.
  Done when: the document and binding are merged, and MCU3 is converted to it with an identical binary
  (or with only an explained diff).
- [ ] **T1.2 Replace `board.c` IO_RST code with a `gpio-hog`** on ~IO_RESET (output-high). *(cm)*
  Done when: MCU3 boots, and the TCA9548A and TCA6424A probe without `board.c`.
- [ ] **T1.3 Make the shield SoC-agnostic.** *(cm)* Remove every `&gpioX`, `&pwmN`, `&dmaN` and STM32 binding include
  from shield overlays. Put SoC-specific glue in `boards/shields/<shield>/boards/<board>.overlay`.
  Done when: `grep -E '&(gpio[a-k]|dma|pwm[0-9])' boards/shields` returns nothing outside `boards/` subfolders.
- [ ] **T1.4 Common Kconfig defaults** for Colibri boards (GPIO, I2C, SPI, FLASH, SPI_NOR, SERIAL) in a shared
  `Kconfig.colibri` that each board sources. *(cm)*

## Phase 2a: Colibri MCU2 (STM32H562RGT6)

- [ ] **T2a.1 Board skeleton** `boards/currentmakers/colibri_mcu2/`: `board.yml` (soc `stm32h562xx`), `Kconfig.colibri_mcu2`,
  `board.cmake` (stlink_gdbserver, openocd `stm32h5x`, jlink `STM32H562RG`, stm32cubeprogrammer), `support/openocd.cfg`,
  `colibri_mcu2.yaml` (twister metadata). *(cm)*
- [ ] **T2a.2 DTS** using `st/h5/stm32h562Xg.dtsi` and `stm32h562rgtx-pinctrl.dtsi` with the pin map from
  hardware-reference §1–2. Clocks: HSE 16 MHz → PLL1 250 MHz SYSCLK, HSI48 + CRS for USB, LSE for the RTC. Peripherals:
  USART1/2, I2C1, SPI1 with W25Q128 (CS PB2, reset PB0, WP PB1) and partitions, TIM3_CH2 PWM, `usb` (device-FS), dual LED,
  slot-count inputs, connector nexus. *(cm)* Depends on T1.1.
  Done when: `west build -b colibri_mcu2 samples/basic/blinky` builds with no DT warnings.
- [ ] **T2a.3 TrustZone stance.** *(cm)* Build as a secure-only image with TZEN=0 (the default option bytes). Document how to
  check the option bytes with STM32CubeProgrammer.
- [ ] **T2a.4 Bring-up on hardware** *(hw)*: console on USART2 at 921600, blinky on both LEDs, the MCU flash JEDEC ID read,
  LittleFS mounted on `/mcu`, CDC-ACM enumerates, MCUmgr `echo` over CDC.
  Done when: the bring-up checklist (T6.3) passes on a Colibri 8 rev B carrier (or a bare module).
- [ ] **T2a.5 WS2812 on H5 GPDMA.** *(ws)* Port or verify the zephyr-ws2812b-pwm STM32 backend for GPDMA (`st,stm32u5-dma`
  cells, TIM3_UP request). Depends on T2a.2.
  Done when: all 9 carrier LEDs show the correct colours, with no flicker during SPI and I2C load.

## Phase 2b: Colibri MCU6 (STM32H735RGV6)

- [x] **T2b.1 Board skeleton** `colibri_mcu6` (soc `stm32h735xx`, openocd `stm32h7x`, jlink `STM32H735RG`). *(cm)*
- [~] **T2b.2 DTS** using `st/h7/stm32h735Xg.dtsi` and `stm32h735rgvx-pinctrl.dtsi`. **Set `&pwr` power-supply to the SMPS
  configuration that matches the schematic before the first flash (F5).** Clocks: HSE 16 MHz → 550 MHz (VOS0), with the
  HSI48 or PLL3 path for USB. No LSE, so the RTC uses LSI (F6). USB = OTG_HS with the embedded FS PHY on PA11/12. *(cm)* Depends on T1.1.
- [ ] **T2b.3 Memory map and cache.** *(cm, rt)* Choose `zephyr,sram` (AXI SRAM 320 kB) and `zephyr,dtcm`, place DMA buffers
  (WS2812, SPI) in a `zephyr,memory-attr` no-cache region, and decide where the slot code arena lives (ITCM 64 kB is the natural
  fit for executable code).
- [~] **T2b.4 Bring-up on hardware** (same checklist as T2a.4). *(hw)*
  2026-11-29, MCU6 rev A on Colibri 8 rev B, ST-LINK/V2.1, blinky:
  - [x] SWD connect. Factory option bytes: RDP 0, TCM_AXI_SHARED = 64 KB ITCM / 320 KB AXI, CPU_FREQ_BOOST = 0.
  - [x] Direct SMPS supply. PWR_CR3 = 0x00010044 (SMPSEN = 1, LDOEN = 0) after boot.
  - [x] 520 MHz from HSE 16 MHz via PLL1, VOS0 ready. No faults.
  - [x] PB14 toggles at 1 Hz, seen in GPIOB ODR over SWD. Colour still to be confirmed by eye.
  - [x] PB14 confirmed **green** by eye (so PB13 = red, as on MCU3).
  - [x] USB CDC-ACM (device_next) enumerates on OTG_HS + the embedded FS PHY (HSI48). The shell runs over it.
  - [x] W25Q128 on module: JEDEC EF 40 18, read/erase/write/read OK.
  - [x] Carrier I2C: TCA9548A, TCA6424A, HDC2010 answer. Carrier flash JEDEC/QE OK (see the validation results log).
  - [ ] USART2 console on J2 (no adapter yet), `/mcu` LittleFS, MCUmgr echo.
  Notes: 550 MHz needs CPU_FREQ_BOOST set first, so the board runs 520 MHz. `CONFIG_STM32_ENABLE_DEBUG_SLEEP_STOP=y` is in
  the defconfig during bring-up. Without it the debug port goes dark in WFI. CubeProgrammer `mode=HOTPLUG` still fails
  on the running target, while OpenOCD hot attach (`support/openocd.cfg`) works. Flash with `west flash -r stm32cubeprogrammer`
  (connect under reset; NRST is wired).
- [ ] **T2b.5 WS2812 on H7 DMA + DMAMUX** *(ws)*, including D-cache coherency of the PWM buffer.

## Phase 2c: Colibri MCU7 (RP2350A)

- [ ] **T2c.1 Board skeleton** `colibri_mcu7` with soc `rp2350`, variant `rp2350a`, cpucluster `m33`, so the target is
  `colibri_mcu7/rp2350a/m33`. Use `boards/raspberrypi/rpi_pico2` as the template (UF2/picotool/openocd runners, boot2 or
  image-definition block). *(cm)* Delete the broken `streamline_rp_2354` draft (it contains STM32 clock nodes) or fix it separately.
- [ ] **T2c.2 DTS** using `raspberrypi/rpi_pico/rp2350a.dtsi`: 12 MHz XOSC, UART0 (GPIO12/13, console), UART1 (GPIO20/21, comm),
  I2C0 (GPIO16/17), SPI1 (GPIO10/11/8, CS through cs-gpios), LEDs GPIO14/15, slot count GPIO0–4, AUX GPIO22–25, IO_RST GPIO18
  (gpio-hog), USB device. Use **QSPI flash partitions** for code, `/mcu` LittleFS and settings (F7). *(cm)* Depends on T1.1.
- [ ] **T2c.3 WS2812 via PIO** on GPIO6 using upstream `worldsemi,ws2812-rpi_pico-pio`. Account for the inverting 2N7002 on
  the carrier: invert the PIO output (GPIO `outover`) or the bit pattern. *(cm)*
  Done when: the carrier LEDs work from MCU7.
- [ ] **T2c.4 Flashing and recovery** *(cm)*: document BOOT0 → BOOTSEL (inverted through Q1), UF2 drag-and-drop, picotool and
  SWD with a debug probe. No SWO.
- [ ] **T2c.5 Bring-up on hardware** (same checklist as T2a.4). *(hw)*
- [ ] **T2c.6 (optional) Second core.** Decide whether core 1 or the Hazard3 cores are used, for example for a slot co-processor.

## Phase 3: Colibri 8 rev B carrier shield

- [ ] **T3.1 New shield `colibri_8` (rev B)** *(cm)*. Freeze the existing one as `colibri_8_reva` per D2.
  Contents: TCA9548A @0x70 with ch0–ch7, TCA6424A @0x22 on ch0, HDC2010 @0x40 on ch0, slot EEPROMs @0x50 on ch1–7, slot
  power/reset `gpio-leds` with **index 0 = comm slot** and 1–7 = I/O slots, carrier flash with partitions, a 9-LED WS2812 chain
  (through `colibri_led_status`), and the watchdog pins. Uses only connector labels (T1.3). Depends on T1.1 and T1.3.
- [ ] **T3.2 Carrier flash chip select.** *(cm)* Implement the D3 choice. For option (a): drive ~SPICS1/~SPICS2 low at init
  (sub-address 00) and use CS_EN0 (TCA idx 16) as the flash `cs-gpios`. Keep the `shield.c` "all CS high, then settle" logic.
  Done when: LittleFS on `/carrier` survives 1000 mount/write/remount cycles with slot traffic interleaved.
- [ ] **T3.3 Slot SPI sub-select API.** *(cm, rt)* Expose a function or driver for setting the SPICS1/2 sub-address for a
  slot transaction (for example `colibri_slot_spi_select(slot, sub)`), so slot drivers no longer poke PA4/PA8 directly.
- [ ] **T3.4 Slot power sequencing.** *(cm)* Default all slots and the comm slot off. Provide a power-on-plus-reset-release
  helper with configurable delays. Document that slot EEPROMs are only readable when the slot is powered (see the runtime commit
  "eeprom-reading mystery").
- [ ] **T3.5 HDC2010 sensor.** *(cm)* Enable `ti,hdc20xx` and verify the readings. `~INT` is not connected, so use polling only.
- [ ] **T3.6 External watchdog (STWD100).** *(cm)* Decide whether to use it (F4). If yes: a small driver or a
  `zephyr,gpio-watchdog`-style kicker on AUX2, enabled by AUX1 only after boot is complete. Long flash erases must kick it.
- [ ] **T3.7 Carrier identity (Q1).** *(cm, rt)* Implement whatever Q1 decides.
- [ ] **T3.8 Shield sample** `samples/carrier_bringup`: I2C mux scan per channel, read EEPROM headers of powered slots, carrier
  flash JEDEC/LittleFS test, LED chase, HDC2010 read, SLOT_AVAIL readout. *(cm)*
  Done when: it runs green on MCU2 + Colibri 8 rev B.

- [ ] **T3.9 Rev B validation for rev C.** *(hw, cm)* Carry out [carrier-rev-c-validation.md](carrier-rev-c-validation.md):
  the bench firmware (`samples/carrier_bench`), V0, C1–C10, P1–P6 and S1–S6. Depends on T0.3. The bench firmware can run
  on MCU3 before T1.x is finished.
  Done when: the rev C change list in that document is final and each item has a recorded result.

## Phase 4: Communications slot and Ethernet

- [!] **T4.1 Resolve F1 (chip-select conflict).** *(hw)* Blocked on D1. With option A: rework the rev A boards (bodge) and
  plan Ethernet module rev B.
- [ ] **T4.2 Comm shield `colibri_comm_ethernet`.** *(cm)* Stacks on `colibri_8`. Contents: a `wiznet,w5500` node on
  `colibri_spi`, `int-gpios` = ~COMM_INT (AUX3), `reset-gpios` = TCA6424A idx 8 (P10), the CS per D1, a power-enable hook for
  TCA idx 0, the comm EEPROM `atmel,at24` on ch0 @0x50 (128 KiB, 16-bit address), and `spi-max-frequency` starting at 8 MHz and
  then raised. Depends on T3.1 and T4.1.
- [ ] **T4.3 Comm slot power and reset ordering.** *(cm)* The W5500 must be powered (P00) and released from reset (P10)
  **before** the `eth_w5500` driver initialises. Either control it with init priorities after TCA6424A, or use a regulator node
  (`regulator-fixed` on TCA idx 0) referenced by the W5500.
- [ ] **T4.4 MAC address.** *(cm, rt)* Read the MAC from the comm module EEPROM (vendor area, an agreed offset) and fall back
  to `zephyr,random-mac-address`. Add the offset to the EEPROM layout spec.
- [ ] **T4.5 Ethernet sample** `samples/ethernet`: DHCPv4, ping, and TCP echo, plus throughput measured with `zperf`.
  *(cm)* Done when: DHCP succeeds and sustained zperf TCP reaches at least 1 Mbit/s on MCU2. Record the numbers for each MCU.
- [ ] **T4.6 Comm module detection.** *(cm, rt)* At boot: power the comm slot, read the EEPROM model ID, and enable the
  matching driver. Devicetree is static, so either build per comm module with `--shield`, or keep all comm drivers with
  `status="okay"` and defer their init (`zephyr,deferred-init` + `device_init()`) until the module is identified.
  **Decision D4:** pick one. Deferred init is recommended, because one firmware then serves every comm module.
- [ ] **T4.7 Later comm modules** (stubs only for now): `colibri_comm_rs485` (USART1, CTRL = DE), `_lora`, `_wifi`.
  The rev B Modbus/RS-485 path moves here (see F3).

## Phase 5: colibri-runtime on the new MCUs *(rt)*

- [ ] **T5.1 Per-board overlays in the runtime** (`boards/colibri_mcu{2,6,7}.overlay`). Move the MCU3-specific `sram0` resize
  and `slot_code_arena` address out of `app.overlay`.
- [ ] **T5.2 Port the code arena to ARMv8-M** (H562, RP2350): base/limit MPU regions and MAIR attributes, with XN cleared
  only on the arena (G1).
- [ ] **T5.3 Code arena on Cortex-M7** (H735): place it in ITCM or AXI SRAM, clean the D-cache and invalidate the I-cache after
  loading, and adjust the MPU (G1).
- [ ] **T5.4 Slot driver ABI check on M7 and M33** with at least `io_aiv`, `io_dio1` and `io_ssr` (G2).
- [ ] **T5.5 USB device_next migration**: CDC-ACM console/MCUmgr on all boards (G3).
- [ ] **T5.6 Modbus/RS-485 for rev B**: remove the PB12/PB15 usage and route Modbus through the comm module abstraction (T4.6/T4.7).
- [ ] **T5.7 MCUmgr over UDP** (SMP UDP transport) once Ethernet works.
- [ ] **T5.8 Footprint report.** Flash/RAM per board compared with the T0.3 baseline. Confirm the headroom goal behind dropping MCU3.

## Phase 6: Quality, CI and delivery

- [ ] **T6.1 Twister build CI** (GitHub Actions, `zephyrproject-rtos/ci` image or the SDK action): build blinky, carrier_bringup
  and ethernet for every board × shield combination on each push. *(cm)*
- [ ] **T6.2 Board docs** `boards/currentmakers/<board>/doc/index.rst` with a picture, pin table (from hardware-reference) and
  flashing instructions. *(cm)*
- [ ] **T6.3 Hardware bring-up checklist** `specifications/bringup-checklist.md`: power, SWD connect, console, LEDs, flash
  ID, LittleFS, USB, I2C scan, carrier functions, Ethernet. Use one copy per board in the sign-off. *(cm)*
- [ ] **T6.4 MCUboot** (pending Q5): partition layouts per board (H562/H735: internal 1 MB with the secondary slot in external
  flash; RP2350: everything in QSPI), image signing, and updates over USB and Ethernet.
- [ ] **T6.5 Decide the fate of MCU3**: keep building it in CI as legacy, or remove it once MCU2 is at feature parity.

---

## Appendix: reference numbers

| Build | Flash | RAM | Notes |
|-------|-------|-----|-------|
| colibri_mcu3 + colibri_carrier, runtime @ T0.3 | — | — | fill in |
