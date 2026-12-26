# Task list

Status legend: `[ ]` todo, `[~]` in progress, `[x]` done, `[!]` blocked.
Each task has an **ID**, its **dependencies**, and the **done-when** criterion that closes it.
Repo tags: *(cm)* = this repo, *(rt)* = colibri-runtime, *(ws)* = zephyr-ws2812b-pwm, *(hw)* = hardware.

Suggested order: Phase 0 → Phase 1 → MCU2 (Phase 2a) → carrier rev B (Phase 3) → Ethernet (Phase 4) →
MCU6 and MCU7 (Phases 2b and 2c) in parallel → runtime (Phase 5) → CI and updates (Phase 6).
MCU6 is the bench board and the reference. MCU2 shares MCU6's STM32 pin map, so only the SoC changes, and it is
ARMv8-M like MCU7, so it surfaces the ARMv8-M MPU work.

---

## Phase 0: Ground work and decisions

- [x] **T0.1 Decide D1–D3 and answer Q1–Q5** (see findings-and-decisions.md). *(hw)* Done 2026-12-03 (Q3 from the
  netlist, Q6/Q7 too).
- [x] **T0.2 Development workflow.** *(cm)* Resolved 2026-12-01 by the workspace reorganization: the workspace
  (`~/dev/currentmakers/colibri-zephyr`, manifest repo `colibri-manifest`) holds the only checkout of this
  repository, so local board edits are what gets built, without `BOARD_ROOT`.
- [~] **T0.3 Baseline.** *(cm, rt)* 2026-12-03: the tweaks of this working tree (I2C fast mode, 8 MHz carrier flash,
  CS settle delay) are committed (`e9ac521`).
  **The reference is MCU6 + Colibri 8 rev B.** Record a known-good build of colibri-runtime on
  `colibri_mcu6` with the rev B carrier shield, with its flash/RAM usage, as the reference.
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
  Done when: the document and binding are merged, and MCU6 is converted to it with an identical binary
  (or with only an explained diff).
- [ ] **T1.2 ~IO_RESET as a `gpio-hog`** (output-high) on every board, with no board code. *(cm)*
  Done when: MCU6 boots, and the TCA9548A and TCA6424A probe without board code.
- [ ] **T1.3 Make the shield SoC-agnostic.** *(cm)* Remove every `&gpioX`, `&pwmN`, `&dmaN` and STM32 binding include
  from shield overlays. Put SoC-specific glue in `boards/shields/<shield>/boards/<board>.overlay`.
  Done when: `grep -E '&(gpio[a-k]|dma|pwm[0-9])' boards/shields` returns nothing outside `boards/` subfolders.
- [ ] **T1.4 Common Kconfig defaults** for Colibri boards (GPIO, I2C, SPI, FLASH, SPI_NOR, SERIAL) in a shared
  `Kconfig.colibri` that each board sources. *(cm)*

## Phase 2a: Colibri MCU2 (STM32H562RGT6)

- [x] **T2a.1 Board skeleton** *(done 2026-12-18: runners stm32cubeprogrammer (default), openocd `stm32h5x`, pyocd
  `stm32h562rgtx`, jlink; not yet run on hardware)* `boards/currentmakers/colibri_mcu2/`: `board.yml` (soc `stm32h562xx`), `Kconfig.colibri_mcu2`,
  `board.cmake` (stlink_gdbserver, openocd `stm32h5x`, jlink `STM32H562RG`, stm32cubeprogrammer), `support/openocd.cfg`,
  `colibri_mcu2.yaml` (twister metadata). *(cm)*
- [x] **T2a.2 DTS** *(done 2026-12-18, pins checked against the rev C netlist `b4826e8`. Changes from the plan below: USB
  is clocked from PLL3 Q = 48 MHz off the crystal, because Zephyr has no CRS support for the H5 (only C0/G0/U0); SRAM1-3
  are merged into one 640 KB `zephyr,sram`; LSE drive 2 for the 12.5 pF Q13FC135; RTC on LSE, IWDG enabled. Blinky,
  the bench shell, `samples/ethernet` and colibri-runtime build, with no DT warnings.)* using `st/h5/stm32h562Xg.dtsi` and `stm32h562rgtx-pinctrl.dtsi` with the pin map from
  hardware-reference §1–2. Clocks: HSE 16 MHz → PLL1 250 MHz SYSCLK, HSI48 + CRS for USB, LSE for the RTC. Peripherals:
  USART1/2, I2C1, SPI1 with W25Q128 (CS PB2, reset PB0, WP PB1) and partitions, TIM3_CH2 PWM, `usb` (device-FS), dual LED,
  slot-count inputs, connector nexus. *(cm)* Depends on T1.1.
  Done when: `west build -b colibri_mcu2 samples/basic/blinky` builds with no DT warnings.
- [~] **T2a.3 TrustZone stance.** *(cm)* 2026-12-18: the board builds without TF-M, for TZEN = 0 (noted in the defconfig).
  Still to document: checking the option bytes with STM32CubeProgrammer. Build as a secure-only image with TZEN=0 (the default option bytes). Document how to
  check the option bytes with STM32CubeProgrammer.
- [ ] **T2a.4 Bring-up on hardware** *(hw)*: console on USART2 at 921600, blinky on both LEDs, the MCU flash JEDEC ID read,
  LittleFS mounted on `/mcu`, CDC-ACM enumerates, MCUmgr `echo` over CDC.
  Done when: the bring-up checklist (T6.3) passes on a Colibri 8 rev B carrier (or a bare module).
- [~] **T2a.5 WS2812 on H5 GPDMA.** *(ws)* 2026-12-18: the backend's Kconfig accepts `DMA_STM32U5`, and the carrier
  shield's `colibri_mcu2.overlay` uses GPDMA1 channel 7, request 81 (TIM3_UP), TIM3 prescaler 0. Builds; not run on
  hardware. Port or verify the zephyr-ws2812b-pwm STM32 backend for GPDMA (`st,stm32u5-dma`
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
  - [x] PB14 confirmed **green** by eye (so PB13 = red).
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

- [ ] **T2c.0 MCU7 rev A bare-metal validation** *(hw, cm)*, in a session of its own, before MCU7 rev B is ordered
  and before any Zephyr work on MCU7: SWD, the UARTs, the LEDs (GPIO14 = red, GPIO15 = green), SPI, I2C and WS2812.
  Rev A has its USB pair swapped (Q4), so USB is not part of it. The bare-metal project is removed afterwards.
- [x] **T2c.1 Board skeleton** *(done 2026-12-10, builds; not yet run on hardware. Zephyr work on MCU7 rev A started
  before T2c.0, after a blinky had run on the module.)* `colibri_mcu7` with soc `rp2350`, variant `rp2350a`, cpucluster `m33`, so the target is
  `colibri_mcu7/rp2350a/m33`. Use `boards/raspberrypi/rpi_pico2` as the template (UF2/picotool/openocd runners, boot2 or
  image-definition block). *(cm)* Delete the broken `streamline_rp_2354` draft (it contains STM32 clock nodes) or fix it separately.
- [x] **T2c.2 DTS** *(done 2026-12-10: 4 MiB code, 11.9 MiB /mcu, 128 KiB settings; with colibri_carrier_noflash
  /mcu and /carrier get 5.9 MiB each. IO_RST, ~SPICS1/2 as hogs. Untested on hardware.)* using `raspberrypi/rpi_pico/rp2350a.dtsi`: 12 MHz XOSC, UART0 (GPIO12/13, console), UART1 (GPIO20/21, comm),
  I2C0 (GPIO16/17), SPI1 (GPIO10/11/8, CS through cs-gpios), LEDs GPIO14/15, slot count GPIO0–4, AUX GPIO22–25, IO_RST GPIO18
  (gpio-hog), USB device. Use **QSPI flash partitions** for code, `/mcu` LittleFS and settings (F7). *(cm)* Depends on T1.1.
- [x] **T2c.3 WS2812 via PIO** *(done 2026-12-10 on Colibri 8 rev B: pad output override inverted, and the waveform
  stretched for the slow DIN rise through R75 = 10 k: `bit-waveform = <6 4 6>` at 500 kHz, in
  colibri_carrier/boards/colibri_carrier/colibri_mcu7_rp2350a_m33.overlay. Colours and GRB order verified on all
  8 driven LEDs; the 9th (X7) waits for chain-length 9, finding F3)* on GPIO6 using upstream `worldsemi,ws2812-rpi_pico-pio`. Account for the inverting 2N7002 on
  the carrier: invert the PIO output (GPIO `outover`) or the bit pattern. *(cm)*
  Done when: the carrier LEDs work from MCU7.
- [ ] **T2c.4 Flashing and recovery** *(cm)*: document BOOT0 → BOOTSEL (inverted through Q1), UF2 drag-and-drop, picotool and
  SWD with a debug probe. No SWO.
- [ ] **T2c.5 Bring-up on hardware** (same checklist as T2a.4). *(hw)* 2026-12-10, MCU7 rev A on Colibri 8 rev B
  (noflash) with Comm Ethernet: the runtime boots; slot strap, I2C mux/expander, all slot EEPROMs, slot drivers from
  EEPROM in the code arena (AIV ADC readings), NVS, both LittleFS mounts and Ethernet (ping) work. Needed: Pico SDK
  flash code in RAM (board CMakeLists.txt: `.time_critical` in .ramfunc, flash.c relocated, boot2_copyout in
  COLIBRI_RWX) because of CONFIG_ARM_MPU. Hakkas starts (missing directories are created at boot), WS2812 works
  (T2c.3). Open: USB (rev A pair swapped), watchdog, UART1 to the comm slot.
- [ ] **T2c.6 (optional) Second core.** Decide whether core 1 or the Hazard3 cores are used, for example for a slot co-processor.

## Phase 3: Colibri 8 rev B carrier shield

- [ ] **T3.1 New shield `colibri_8` (rev B)** *(cm)*. Rev A is not supported (D2): the rev B description replaces it.
  Contents: TCA9548A @0x70 with ch0–ch7, TCA6424A @0x22 on ch0, HDC2010 @0x40 on ch0, slot EEPROMs @0x50 on ch1–7, slot
  power/reset `gpio-leds` with **index 0 = comm slot** and 1–7 = I/O slots, carrier flash with partitions, a 9-LED WS2812 chain
  (through `colibri_led_status`), and the watchdog pins. Uses only connector labels (T1.3). Depends on T1.1 and T1.3.
- [ ] **T3.2 Carrier flash chip select.** *(cm)* Implement the D3 choice. For option (a): drive ~SPICS1/~SPICS2 low at init
  (sub-address 00) and use CS_EN0 (TCA idx 16) as the flash `cs-gpios`. Keep the `shield.c` "all CS high, then settle" logic.
  Done when: LittleFS on `/carrier` survives 1000 mount/write/remount cycles with slot traffic interleaved.
- [ ] **T3.3 Slot SPI sub-select API.** *(cm, rt)* Expose a function or driver for setting the SPICS1/2 sub-address for a
  slot transaction (for example `colibri_slot_spi_select(slot, sub)`), so slot drivers no longer poke PA4/PA8 directly.
- [ ] **T3.4 Slot power sequencing.** *(cm)* I/O slots 1–7 may default off; **the comm slot (0) is never switched** (T4.3:
  on rev B nothing drives P00 low, on rev C its supply is hard-wired). Follow T4.3's power-cycle rules for slots
  1–7 (signals low or high-impedance before power-on, the bleeder downtime). Provide a power-on-plus-reset-release
  helper with configurable delays. Document that slot EEPROMs are only readable when the slot is powered (see the runtime commit
  "eeprom-reading mystery").
- [ ] **T3.5 HDC2010 sensor.** *(cm)* Enable `ti,hdc20xx` and verify the readings. `~INT` is not connected, so use polling only.
- [ ] **T3.6 External watchdog (STWD100).** *(cm)* Rev C only: on rev B it stays disabled (F4, decided 2026-12-03).
  A small driver or a
  `zephyr,gpio-watchdog`-style kicker on AUX2, enabled by AUX1 only after boot is complete. Long flash erases must kick it.
- [ ] **T3.7 Carrier identity (Q1).** *(cm, rt)* Until rev C: hard-coded in the firmware, no hardware store. The comm
  module stays slot 0. On rev C: read the carrier EEPROM (main I2C bus, 0x52/0x53, see Q1) and drop the hard-coded identity.
- [ ] **T3.8 Shield sample** `samples/carrier_bringup`: I2C mux scan per channel, read EEPROM headers of powered slots, carrier
  flash JEDEC/LittleFS test, LED chase, HDC2010 read, SLOT_AVAIL readout. *(cm)*
  Done when: it runs green on MCU2 + Colibri 8 rev B.

- [ ] **T3.9 Rev B validation for rev C.** *(hw, cm)* Carry out [carrier-rev-c-validation.md](carrier-rev-c-validation.md):
  the bench firmware (`samples/carrier_bench`), V0, C1–C10, P1–P6 and S1–S6. Depends on T0.3. The bench firmware can run
  on MCU6 before T1.x is finished.
  Done when: the rev C change list in that document is final and each item has a recorded result.

## Phase 4: Communications slot and Ethernet

- [!] **T4.1 Resolve F1 (chip-select conflict).** *(hw)* Blocked on D1. With option A: rework the rev A boards (bodge) and
  plan Ethernet module rev B.
- Interim for F1 (2026-12-02): the bench rev B carrier has U5 removed. The stackable shield
  `colibri_carrier_noflash` deletes the carrier flash node and splits the module W25Q128 into 8 x 2 MiB partitions
  (`/mcu` 0x000000, `/carrier` 0x200000, `settings_mcu` 0x400000, `settings_carrier` 0x600000, 4 spare). Verified on
  MCU6: both LittleFS volumes mount, and a write/read on `/carrier` works.
- [~] **T4.2 Comm shield `colibri_comm_ethernet`.** 2026-12-02: shield written (W5500 at spi1 CS index 1 = CS_EN0,
  ~INT via `mcu_connector` 3, reset TCA idx 8, random MAC, 8 MHz). On MCU6 the W5500 initialises (RTR read back).
  The carrier shield needs polled SPI (`CONFIG_SPI_STM32_INTERRUPT=n`): in interrupt mode, CS is released from the
  ISR, which cannot do the TCA6424A I2C write, so CS_EN0 stayed asserted. `NET_INIT_PRIO` is raised to 93 (shield
  Kconfig.defconfig) so the interface is set up after the driver (otherwise MAC 00:00:00:00:00:00).
  2026-12-02, direct cable to the host (r8169, NetworkManager shared/dnsmasq): link negotiates either 100 Mbit/s or
  10 Mbit/s "downshifted" from boot to boot. At 10 Mbit/s, host-to-device frames arrive (ARP learned), but none of the
  device's frames reach the host, although the W5500 consumes them (S0 TX_RD = TX_WR). At 100 Mbit/s, one DISCOVER got
  through (dnsmasq offered 10.42.0.97) and nothing was received. SPI write/read-back of 25,600 bytes was clean. Suspect
  the module's analog front end, the cable or the crystal. **Open: hardware investigation.**
  Same on the home router's switch (long cable): 100 Mbit/s, 0 bytes received in spite of LAN broadcasts, DISCOVERs
  unanswered. Forced 10BASE-T half duplex (`w5500 phy 0`): RX works, TX still unanswered. The MCU clock matches the host
  within ~70 ppm. An attempt to time the W5500 clock with its ARP timer was inconclusive: the timeout followed
  RTR x RCR, not the documented RTR x (RCR + 1). Twice the USB CDC link stalled or dropped while the firmware stayed
  healthy (once when the cable was plugged into the router); not yet explained.
  Bare-metal tester (no Zephyr, no interrupts; used 2026-12-02, then deleted once Zephyr worked): VERSIONR 0x04 and 16 KiB SPI
  pattern test clean. Its first version switched the comm slot off (P00) for 200 ms and on again with the carrier
  powered. Afterwards the W5500 answered on SPI but its command engine (Sn_CR stuck at OPEN) and PHY (no link) were
  dead, under Zephyr too, and stayed so through ~RST pulses and a 5 s P00 off. Suspected cause: the module 3.3 V rail
  is back-powered through its I/O while P00 is off (ch0 I2C pull-ups into the module EEPROM, ~RST/CS_EN0 driven high),
  so the W5500 never gets a clean power-on reset. To confirm: measure the module rail with P00 off; check whether a
  full board power cycle restores the W5500. The tester no longer power-cycles the slot. Same risk in Zephyr: with
  CONFIG_LED the gpio-leds turn P00 off at boot and colibri_comm_ethernet.c turns it on again.
  2026-12-02, after a long full power-off: the W5500 recovered (link at 100 Mbit/s full duplex, OPEN on the first try),
  which supports the back-powering explanation. The tester's SPI1 then hung on its first byte with per_ck (HSI) as the
  SPI123SEL source, even after an RCC reset of SPI1, while pll1_q worked at once (cause not understood; the tester now
  uses pll1_q like Zephyr). Result with the router switch, both at auto-negotiated 100FD and forced 10HD:
  **RX works, TX never reaches the wire intact.** The tester received all 30 ARP requests for its test IP from the host
  (via the router and WiFi) and answered each one, with SEND_OK from the W5500; not one reply, UDP beacon or
  DHCPDISCOVER arrived. Link pulses do get through (auto-negotiation completes; 10HD link stable). Suspect the TX
  analog path (TXP/TXN, termination, magnetics pinout/centre tap). (The tester answered ARP/ping for a fixed test IP and
  sent a numbered UDP broadcast beacon.)
  Direct cable to the host's r8169 (a different cable): at auto-negotiation the W5500 reports link 100FD, but the host
  sees NO-CARRIER. Forced 10HD: the host gets carrier at 10 Mbit/s (link pulses arrive), the W5500 sends 298 frames,
  and the host counts 0 packets and 0 CRC/frame errors, while the W5500 receives the host's frames. TX path per the
  netlist: TXP/TXN, 3R3 (R2/R3), TD+/TD- J1.4/J1.5, 49R9 to VDDA (R6/R7), TCT J1.3 via 10R (R8) to VDDA, 22 nF (C18)
  to GNDA; it matches the reference. Next: multimeter checks of J1 windings, VDDA/TCT/TD± DC levels and solder joints.
  Design review against the working Streamline board (`sl_comm_spi_eth`, same W5500 circuit with discrete HX1188NLT):
  PHY topology identical; JXD6-0001NL symbol and footprint checked against the Pulse datasheet (TD = P4/P5, CT P3 ->
  jack 1/2; RD = P6/P7, CT P8 -> jack 3/6): correct. DRC and schematic parity clean. **Difference: GNDA and GNDD are
  joined only inside the W5500** (AGND pins vs GND pin 29). Streamline joins them with R36 (0R, 1210). On Colibri, all
  VDDA decoupling, the TX centre-tap cap C18, R1 (EXRES1, 12k4, which sets the TX current) and the J1 shield sit on a
  GNDA that has no external path to the module ground; the VDDA (TX drive) current must return through the die.
  Prime suspect for "RX works, TX does not". Bodge to try: link GNDA to GNDD next to U2 (C9.2 GNDA and C10.2 GNDD are
  about 1 mm apart on B.Cu); fix in rev B with a 0R or direct tie. TX routing (about 27 mm, 0.2 mm, 3 vias per leg,
  1.3 mm skew) is untidy but electrically short at 10/100 Mbit/s and cannot explain a total failure at 10 Mbit/s.
  **Confirmed 2026-12-02:** with GNDA bridged to GNDD by hand on the bench module, direct to the host: forced 10HD
  309/309 frames received, auto-negotiated 100FD 598/598, 0 CRC/frame errors, link stable (no drops in 60 s).
  **Module rev B must tie GNDA to GNDD** (0R or direct, next to the W5500, as R36 on Streamline). Other rev A samples need
  the same bodge. Bare metal on the home router (100FD): full DHCP (lease 192.168.100.10 from 192.168.100.1, 86400 s),
  ping from the host over WiFi 100/100 (rtt 15-31 ms, avg 18 ms), 1400-byte pings 20/20, no link drops.
  **Zephyr `samples/ethernet` on the bodged module, home router:** DHCP bound on the first attempt; host -> board ping
  100/100 (avg 8 ms), 1400-byte 20/20; board -> router 10/10 (3 ms), -> 1.1.1.1 10/10 (5 ms); DNS resolves.
  The random MAC gives a new lease on every boot. The earlier "USB CDC stalls" are explained: `net ping` prints
  replies from the net RX thread through the shell; when `zshell.py` closes the port before the command finishes
  (DTR drops, CONFIG_SHELL_BACKEND_SERIAL_CHECK_DTR=y), the shell's TX-done event never comes, the RX thread blocks
  in the shell print and the whole network stops, permanently (reopening the port did not recover it). Bench
  workaround: give zshell a long enough `T=` for commands that keep printing. To fix properly in the runtime: no
  network-thread output through a blocking shell backend.
  Original scope: **T4.2 Comm shield `colibri_comm_ethernet`.** *(cm)* Stacks on `colibri_8`. Contents: a `wiznet,w5500` node on
  `colibri_spi`, `int-gpios` = ~COMM_INT (AUX3), `reset-gpios` = TCA6424A idx 8 (P10), the CS per D1, a power-enable hook for
  TCA idx 0, the comm EEPROM `atmel,at24` on ch0 @0x50 (128 KiB, 16-bit address), and `spi-max-frequency` starting at 8 MHz and
  then raised. Depends on T3.1 and T4.1.
- [~] **T4.3 Comm slot power and reset ordering.** `colibri_comm_ethernet.c` powers the slot (P00) and drives
  ~SPICS1/2 low at POST_KERNEL 91; `CONFIG_ETH_INIT_PRIORITY=92`. **No power toggling at boot (2026-12-02):** switching
  P00 off and on with the carrier powered left the W5500 stuck until a full power-off (see T4.2; suspected
  back-powering of the module rail through its I/O lines, not yet measured). With CONFIG_LED (as in the runtime) the
  gpio-leds driver used to drive all slot power enables low at boot. `slot_ctrl_pwr` is now `colibri,slot-control`
  (binding in `dts/bindings/gpio/`, no driver), same children and order, so P00-P07 keep their rev B pull-up default
  (on) until the comm shield or the runtime drives them; the TCA6424A driver writes the output register before the
  direction, so configuring them active is glitch-free. A BUILD_ASSERT in the comm shield rejects `pwr0` under
  gpio-leds. Verified with CONFIG_LED=y over two MCU resets: DHCP + ping 1.1.1.1 each time. Still open: a safe
  power-cycle sequence for I/O slots 1-7 (below), and the runtime's `slot_set_power_state()` can still switch slot 0
  off at run time.
  **Rev C hardware for safe slot power cycling (2026-12-02, carrier schematic in progress):** I/O slot (ch1-7) I2C
  pull-ups moved to the switched slot rails; 10 k bleeder per switched I/O slot rail. Firmware rules for an I/O slot
  power cycle: (1) stop SPI traffic to the slot and put SCLK/MOSI in high-Z or low, ~RST low; (2) power off; (3) **stay off for the bleeder time**: t = 10 kΩ × C_rail × ln(3.3 / V_end),
  about 3.5 τ to 0.1 V, depending on the module's capacitance (10 µF → 0.35 s, 47 µF → 1.6 s); if the 5 V slot rail gets a bleeder too, use ln(5 / V_end);
  (4) power on with ~RST low, wait for the rail to settle, release ~RST.
  **Decision (2026-12-02): slot 0 (comm) is never power-cycled.** It powers up with the carrier and stays on; comm
  module problems are dealt with without switching its power (reset, re-init). Reason: ch0 also carries the TCA6424A
  (U7, which owns P00) and the HDC2010 (U6), so ch0 pull-ups must stay on +3V3, and those would back-feed a
  switched-off comm rail. **Rev C: no comm power switch at all**: X8 3.3 V hard-wired to +3V3, the MOSFETs and
  R126/R127 go, ch0 keeps R58/R59 on +3V3, P00 controls nothing. Firmware: on rev B nothing switches P00 off, and
  colibri-runtime's `slot_set_power_state()` must refuse slot 0 (not changed yet). On rev C (when the carrier shield is
  changed over to it; no separate variant) there is no comm power line: `colibri_comm_ethernet.c` must then skip the power-up step (pwr0 absent or not a power
  enable), and the runtime's slot-indexed `pwr_pins[]` needs a placeholder or its own handling for slot 0. The power-cycle rules above apply
  to slots 1-7 only.
  **Cold start (2026-12-25):** after a power-on the W5500 driver's single check, a few milliseconds after its ~RST pulse,
  came too early (init -ENODEV, no network until an MCU reset). `colibri_comm_ethernet.c` now releases ~RST and waits up
  to 2 s for the chip's version (VERSIONR) before the driver starts. Verified on the bench with a full power cut.
  Original scope: *(cm)* The W5500 must be powered (P00) and released from reset (P10)
  **before** the `eth_w5500` driver initialises. Either control it with init priorities after TCA6424A, or use a regulator node
  (`regulator-fixed` on TCA idx 0) referenced by the W5500.
- [~] **T4.4 MAC address.** *(cm, rt)* Read the MAC from the comm module EEPROM (vendor area, an agreed offset) and fall back
  to `zephyr,random-mac-address`. Add the offset to the EEPROM layout spec.
  2026-12-03: the random address gave a new DHCP lease at every boot. Now `colibri_comm_ethernet.c` sets a stable,
  locally administered address (`02:` + 5 bytes folded from the MCU's unique device ID, hwinfo) between the W5500
  driver (ETH_INIT_PRIORITY 92) and the net stack (NET_INIT_PRIO 94), through the driver's `set_config`. Verified:
  the same MAC and DHCP address across resets. Still open: the EEPROM offset (a colibri-sdk layout change, the
  user's decision); the EEPROM MAC would then take precedence over the derived one.
- [~] **T4.5 Ethernet sample** `samples/ethernet` (exists: USB shell, net/fs/flash shells, DHCPv4 at boot; boot log
  is held for 8 s and then printed on the USB shell, because J2 has no adapter): DHCPv4, ping, and TCP echo, plus throughput measured with `zperf`.
  *(cm)* Done when: DHCP succeeds and sustained zperf TCP reaches at least 1 Mbit/s on MCU2. Record the numbers for each MCU.
- [ ] **T4.6 Comm module detection.** *(cm, rt)* At boot: power the comm slot, read the EEPROM model ID, and enable the
  matching driver. Devicetree is static, so either build per comm module with `--shield`, or keep all comm drivers with
  `status="okay"` and defer their init (`zephyr,deferred-init` + `device_init()`) until the module is identified.
  **Decision D4:** pick one. Deferred init is recommended, because one firmware then serves every comm module.
- [ ] **T4.7 Later comm modules** (stubs only for now): `colibri_comm_rs485` (USART1, CTRL = DE), `_lora`, `_wifi`.
  The rev B Modbus/RS-485 path moves here (see F3).

## Phase 5: colibri-runtime on the new MCUs *(rt)*

- [~] **T5.1 Per-board overlays in the runtime** (`boards/colibri_mcu{2,6,7}.overlay`). 2026-12-03: the old `app.overlay` (which
  had also been applied to MCU6, putting the kernel RAM and the arena in DTCM) is gone, and
  `boards/colibri_mcu6.overlay`/`.conf` exist. MCU7 since 2026-12-10. MCU2 since 2026-12-18: arena at the top 64 KB of
  the 640 KB SRAM (0x20090000), kernel 576 KB; links (flash 588 KB, RAM 179 KB with Comm Ethernet).
- [ ] **T5.2 Code arena on ARMv8-M** (H562, RP2350): the MCU6 layout (arena above the kernel SRAM, outside every static
  MPU region, G1) in each board overlay; verify on hardware that a slot driver runs there.
- [~] **T5.3 Code arena on Cortex-M7** (H735): place it in ITCM or AXI SRAM, clean the D-cache and invalidate the I-cache after
  loading, and adjust the MPU (G1). 2026-12-03: colibri-runtime links on MCU6. The arena is the top 64 KB of AXI SRAM
  (0x24040000), and the kernel keeps 256 KB, so the SoC's execute-never SRAM region (power-of-two sized) ends below the
  arena. The arena is covered by no static region and is executable through the background map (PRIVDEFENA). The SoC
  keeps its own `mpu_config`, and build asserts check the layout. The loader flushes the D-cache over the window and
  invalidates the I-cache. Modbus is off (T5.6). Not yet run on hardware: needs
  a slot driver loaded and called (T5.4).
- [ ] **T5.4 Slot driver ABI check on M7 and M33** with at least `io_aiv`, `io_dio1` and `io_ssr` (G2).
- [ ] **T5.5 USB device_next migration**: CDC-ACM console/MCUmgr on all boards (G3).
- [ ] **T5.6 Modbus/RS-485 for rev B**: remove the PB12/PB15 usage and route Modbus through the comm module abstraction (T4.6/T4.7).
- [ ] **T5.7 MCUmgr over UDP** (SMP UDP transport) once Ethernet works.
- [ ] **T5.8 Footprint report.** Flash/RAM per board compared with the T0.3 baseline. Every target must leave room for Hakkas and Lua (at least 512 KB SRAM per module).

## Phase 5b: I/O modules of the December 2026 order *(dr = colibri-drivers)*

The module drivers for the boards that arrive in January 2027, written before the hardware (2026-12-18). None of them
has run on hardware yet. Each one is done when it runs on its module in a Colibri 8 slot.

- [~] **T5b.1 I2C/SPI output and DAC drivers** *(dr)*: FET rev C (TCA6408A 0x20), SSR rev C, Relay rev A and TRIAC1 rev C
  (PCA9536 0x41, `common/pca9536-outputs.c`; SSR's old channel off-by-one fixed), AQV rev C (2 × MCP4725, power-on value
  set to 0 V). Build.
- [~] **T5b.2 RTD drivers** *(dr)*: Pt1000 rev C (2 × MAX31865) and Pt100 rev A (1 × MAX31865, 3-wire output channel) on
  `common/max31865.c`, which uses the new `spi_configure` host call (mode 1; colibri-sdk, colibri-runtime). Build.
- [~] **T5b.3 STM32C071 boards** *(cm)*: `colibri_dii`, `colibri_diu`, `colibri_pid1` and `colibri_rs485u` in
  `boards/currentmakers/colibri_io_c071/`, pins from the netlists. Build.
- [~] **T5b.4 DII/DIU** *(dr)*: co-processor firmware (`firmware/digital-inputs`: state, count, frequency, duty per input)
  and the host driver over the I2C register protocol at 0x28. Build.
- [~] **T5b.5 PID1** *(dr)*: co-processor firmware (`firmware/pid1`: MAX31865 + MCP4725 + the PID core) and the host
  driver. Build. The PID core is hakkas' `process/PID` ported (decided 2026-12-18), identical to the block over 600 000
  random closed-loop steps (`firmware/common/tests/compare_hakkas.c`).
- [ ] **T5b.6 RS485U** (use cases from the user, 2026-12-18): first, connecting dumb remote I/O modules **in the same
  cabinet** (a different cabinet needs the RS485I, for common-mode reasons). Later perhaps: passively monitoring and
  mapping existing Modbus traffic, a bridge between two nets, and a multiple-master switch (as in Exomatic EXO3377).
  Its board exists. Equipment descriptor + project file and the high/normal/low scan order decided (2026-12-18); the
  rest is in `colibri-manifest/modbus-remote-io.md`. Steps 1 and 2 (2026-12-18): the co-processor
  firmware (`colibri-drivers/firmware/rs485u`: two Modbus RTU masters, the scheduler, the command protocol; host
  tests). Step 3 (2026-12-18): colibri-runtime compiles the site and equipment descriptors
  (`/carrier/modbus/`), loads the co-processor, publishes values and online state, and writes outputs
  (`colibri-runtime/src/modbus/`; PC tests against the firmware's protocol code). Step 4 (2026-12-18, decided with
  the user): the devices' ports in Hakkas, flat under the RS485U, `ioN-<device>.<variable>` (`.set` for writes,
  `.online`, `.fault` per device); Hakkas' port limit raised to 1024. Next: checked example equipment descriptors,
  and a bench test with real hardware.
- [x] **T5b.7 One PID**: decided 2026-12-18: hakkas' `process/PID` is the reference (the user's Java PID, itself from
  Beauregard's), and PID1 runs a port of it. No proportional-on-measurement for now.
- [ ] **T5b.8 Calibration tools** for PID1 (`pid1-calibration.h`: DAC k, RTD k/m) and Pt100 in
  `colibri-runtime/tools/`.

## Phase 6: Quality, CI and delivery

- [ ] **T6.1 Twister build CI** (GitHub Actions, `zephyrproject-rtos/ci` image or the SDK action): build blinky, carrier_bringup
  and ethernet for every board × shield combination on each push. *(cm)*
- [ ] **T6.2 Board docs** `boards/currentmakers/<board>/doc/index.rst` with a picture, pin table (from hardware-reference) and
  flashing instructions. *(cm)*
- [ ] **T6.3 Hardware bring-up checklist** `specifications/bringup-checklist.md`: power, SWD connect, console, LEDs, flash
  ID, LittleFS, USB, I2C scan, carrier functions, Ethernet. Use one copy per board in the sign-off. *(cm)*
- [ ] **T6.4 MCUboot** (not for the first release, Q5; revisit on rev C, where an update is first written to external
  flash): partition layouts per board (H562/H735: internal 1 MB with the secondary slot in external
  flash; RP2350: everything in QSPI), image signing, and updates over USB and Ethernet.

---

## Appendix: reference numbers

| Build | Flash | RAM | Notes |
|-------|-------|-----|-------|
| colibri_mcu6 + colibri_carrier + colibri_carrier_noflash, runtime @ T0.3 | — | — | fill in |
