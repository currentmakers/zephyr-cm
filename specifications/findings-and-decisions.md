# Findings and open decisions

Found while cross-checking the schematics against the current devicetree (2026-11-29). Severity:
**Blocker** means it stops a target from working, **High** means it causes wrong behaviour or damage risk,
**Medium** means it must be handled in software, and **Low** means it is cosmetic or a cleanup.

## Hardware findings

### F1. Carrier flash and W5500 share one chip select (Blocker for Ethernet on rev B; fixed in the rev C schematic)

- Carrier flash ~CS = `OR(CS_EN0, ~SPICS1, ~SPICS2)`. On the carrier, U3's inputs are pin 1 = ~SPICS1, pin 3 = ~SPICS2
  and pin 6 = CS_EN0.
- W5500 ~SCS = `OR(~SPICS0, ~SPICS1, ~SPICS2)`. On the comm module, U1's inputs are pin 1 = ~SPICS1, pin 3 = ~SPICS2
  and pin 6 = ~SPICS0. The carrier wires the comm slot's ~SPICS0 to the **same net, CS_EN0**.
- Both devices are therefore selected by exactly the same combination. Any transfer to one is also clocked into
  the other. Flash commands corrupt the W5500 registers, W5500 frames can turn into flash commands
  (including erase/program once a WREN byte appears), and the two devices fight over MISO.
- Software cannot separate them. Holding the W5500 in reset during flash access, and putting the flash in deep
  power-down during W5500 access, reduces the risk but does not remove it, because a W5500 frame whose first byte
  is 0xAB wakes the flash.

**D1 decided (2026-11-30): carrier fix in rev C.** CS0 moves to native AUX1, and an inverter on ~SPICS2 makes the flash
decode SPICS = 01 while the comm slot keeps 00 (hardware-reference §3a). Ethernet rev A works unchanged. On rev B boards,
Ethernet still needs the P2/P2-alt bodge.

Options considered:

| Option | Change | Effect |
|--------|--------|--------|
| A (recommended) | Ethernet module rev B, or a bodge on rev A: feed **CTRL (pin 47 = MCU AUX4, a native GPIO)** into U1 instead of ~SPICS0 | The W5500 gets its own fast native-GPIO chip select (with SPICS1/2 held at 00). No conflict. No I2C round-trip per transaction. |
| B | Carrier rev C: give the comm slot its own TCA6424A or native line | Fixes the carrier for all comm modules. More expensive, and still slow if the line is on the TCA. |
| C | Do not fit or use the carrier flash when a comm module is present | No rework, but every comm module loses carrier storage, and the flash still sees all W5500 traffic unless it is removed. |

### F2. SPI chip selects through the I2C expander are slow (Medium, performance)

Every slot and carrier-flash transaction toggles a TCA6424A pin, which costs an I2C write behind the TCA9548A mux
(and possibly a mux channel switch) before *and* after the transfer. At 400 kHz this adds roughly 0.2–0.5 ms per
transaction. That is acceptable for EEPROM-style slot drivers and LittleFS metadata, but bad for a network
controller. This is another reason to choose option A in F1. The runtime notes already show the stack-depth cost
of this path (`CONFIG_MAIN_STACK_SIZE=4096` comment).

### F3. The current carrier overlay describes rev A, not rev B (High)

Each point below must change for rev B:

- `eeprom0` on ch0 (carrier EEPROM) no longer exists. On rev B, 0x50 on ch0 is the comm module EEPROM, which is
  present only when a module is fitted.
- Carrier flash `cs-gpios = <&tca6424 16 …>` is no longer enough: ~SPICS1 and ~SPICS2 must also be low.
- TCA6424A pin 0/8 (`pwr0`/`rst0`) is now **the comm slot**, not an I/O slot.
- WS2812 `chain-length` is 9, not 8. The new LED (D32) is **first** in the chain, so every LED index the runtime
  uses shifts by +1. **Done 2026-12-10:** chain-length 9, and the shield's `colibri,status-leds` node maps slot
  numbers to chain positions (`slot-leds`, `mcu-led`), so the runtime's LED[n] is the LED at slot n.
- `rs485_ctrl` on PB15 and the runtime's Modbus `de-gpios = <&gpiob 12>`: RS-485 has moved to a comm module.
  On rev B, PB12 is ~COMM_INT and PB15 is COMM_CTRL.
- The overlay references `&gpioa`, `&gpiob`, `&pwm3`, `&dma1` and STM32 DMA cells, so it cannot work on MCU6 (a
  different DMA) or MCU7 (no STM32 at all).

**D2 decided (2026-12-03): rev A is not supported.** Colibri 8 rev A was discontinued long ago and never shipped.
Rev B is the current prototype and will not ship to customers either; rev C is the first product. The rev B shield
replaces the rev A description (T3.1); no frozen `colibri_8_reva` is kept.

### F4. External watchdog on the carrier (Medium; rev C moves ~WD_ENABLE to TCA6424A P20 and U10 to 3.3 V)

The STWD100 timeout is about 1.6 s typical. It is disabled by a pull-up on ~WD_ENABLE (AUX1). If firmware ever
drives AUX1 low, it must kick AUX2 continuously, including during long flash erases and LittleFS formatting.
Otherwise WDO pulls the main buck's EN low and **the whole board is power-cycled**, including every slot and the
comm module. It is not just an MCU reset. Today no code touches it.

**Decided (2026-12-03): the watchdog stays disabled on rev B.** On rev B the STWD100 runs from 5 V while the MCU
drives WDI and ~WD_ENABLE at 3.3 V (Q7), so it is not used; it is primarily a customer safety feature. Rev C fixes the
supply (U10 at 3.3 V) and is where T3.6 is done.

### F5. MCU6 power-supply configuration must match the hardware (resolved 2026-11-29)

The schematic shows the SMPS feeding VCORE directly: VLXSMPS → L2 → VFBSMPS and VCAP tied together. Configure
`&pwr { power-supply = … }` to match before the first flash, and confirm against the H735 datasheet's supply
configuration figures. If it is wrong, the part locks up and you must reconnect with connect-under-reset and
mass-erase it.

**Resolved:** `power-supply = "smps-direct"` in `colibri_mcu6.dts`, checked against the netlist (L2 2.2 µH, C20 220 pF
snubber on VLXSMPS, 3×2.2 µF + 10 µF on VCAP) and on hardware: PWR_CR3 = 0x00010044 after boot, VOS0 reached, running at 520 MHz.

### F6. MCU6 has no LSE crystal (Low)

The RTC and LPTIM must use LSI, and the timekeeping accuracy is correspondingly poor. MCU2 does have an LSE.

### F7. MCU7 has no separate storage flash (Medium)

The 16 MB QSPI flash holds both the XIP image and the data. The `storage-mcu-partition` alias, LittleFS and NVS
must be partitions on `&flash0` (QSPI). Erasing or writing while running XIP needs the RAM-resident flash routines,
which the Zephyr rp2350 flash driver provides. Don't assume the "MCU flash on SPI1, CS PB2" pattern.

### F8. Carrier flash /HOLD and /WP are floating (Low)

This is harmless only while the W25Q128JV's QE bit stays 1 (the factory default for -IQ). Never clear QE. Consider
pull-ups in the next carrier revision.

### F9. Chip selects float at power-up (High, found on hardware 2026-11-29; fixed in the rev C schematic)

Colibri 8 rev B has no pull-ups on CS_EN0–7 (TCA6424A P20–P27, inputs until configured) or on ~SPICS1/~SPICS2, and the MCU
modules have none on PA4/PA8. Measured on the bench, all of them read low before firmware. The carrier flash's
`OR(CS_EN0, ~SPICS1, ~SPICS2)` is therefore active, and so is every slot's ~SS, from power-up until firmware drives the
lines. Meanwhile the carrier flash shares MISO with the on-module flash. Every early read of the on-module flash, the
bootloader included, can collide with it. **Firmware mitigation (done for MCU6):** gpio-hog PA4/PA8 high in the board DTS,
which deselects the carrier flash and the comm module at GPIO init, before I2C. Do the same on MCU2 and MCU7. Slot ~SS
still floats until the shield sets the TCA6424A. **Rev C:** 10 k pull-ups on CS_EN0–7 (validation C11, change-list item 11).

## Software gaps

### G1. MPU code arena (resolved for MCU6 2026-12-03; to verify on MCU2/MCU7)

The runtime no longer builds an MPU table of its own. The arena lies directly above the kernel SRAM
(`boards/<board>.overlay`), outside every static MPU region, and is executable through the background memory map
(Zephyr enables the MPU with PRIVDEFENA). The loader cleans the D-cache over the window and invalidates the I-cache
(Cortex-M7). The H562 and RP2350 are **ARMv8-M**, with byte-granular region limits, so the same layout should work
there; check that their SoC tables don't cover the arena and that the background map is executable for SRAM.

### G2. ARM PIC slot drivers and core compatibility (Medium)

Drivers in the I/O-module EEPROM are compiled for the Cortex-M4. Thumb-2 code runs on the M7 and M33. The float
ABI must be single-precision hard-float (or soft-float) for all targets, and the host-API addresses must not be
baked in. Verify this with an existing driver (`colibri-drivers/io_aiv` …) on each core.

### G3. USB stack (Medium)

The runtime uses the legacy `CONFIG_USB_DEVICE_STACK`, which is deprecated upstream. The RP2350 and the newer
STM32 UDC drivers target `USB_DEVICE_STACK_NEXT`. Migrate CDC-ACM and MCUmgr-over-CDC to device_next once,
for all boards.

### G4. WS2812 driver per SoC family (Medium)

`zephyr-ws2812b-pwm` has an STM32 backend that has been tested on F4 DMA v1 only. The H562 uses **GPDMA**
(`st,stm32u5-dma` cells), the H735 uses **DMA + DMAMUX**, and the RP2350 should use the upstream
`worldsemi,ws2812-rpi_pico-pio` driver instead.

### G5. Chip select with more than one line (Medium)

Zephyr `cs-gpios` gives each device a single GPIO. The carrier flash needs CS_EN0 together with fixed levels on
SPICS1/2, and multi-function slots need SPICS1/2 as sub-address bits. **Decision D3:** for each slot, either
(a) hold SPICS1/2 low by default, use only the primary CS in DT, and let the runtime set the sub-address for slot
drivers, or (b) write a small `currentmakers,colibri-spi-select` driver that asserts a GPIO pattern per child. (a)
is enough for carrier flash and W5500 after F1 option A. (b) is cleaner long-term.

**D3 decided (2026-12-03): option (a).** SPICS1/2 address the sub-devices of a module with more than one SPI device
(for example the Colibri Pt1000, two MAX31865). They take effect only while the slot's own ~SPICS0 is low, so the
slot CS stays the one `cs-gpios` entry in DT, SPICS1/2 are held low by default, and the runtime sets the
sub-address before a transfer to a multi-device module.

## Open questions for the hardware owner

- Q1 **(decided 2026-12-03, see below)**: The carrier EEPROM was dropped from rev B by mistake and will return in rev C. On rev A it was **slot 0** in
  the runtime: a standard `eeprom_layout_t` image built by `colibri-drivers` (`add_colibri_driver(carrier … "Colibri 8"
  1025 A)`) that held the identity, serial, links, calibration block and the **carrier PIC driver**
  (`colibri-drivers/carrier/carrier.c`, still a stub with TODOs for the watchdog kick and HDC2010 publishing). The
  runtime loads it like any slot (`slots.c`, loop from 0). On rev B, `eeprom0` (ch0 @0x50) now resolves to the
  **comm module's** EEPROM, so slot 0 silently becomes "the comm module". With no comm module fitted, it reads as
  empty. Until rev C, where do the carrier identity and carrier driver live? Suggestion: a small reserved region
  at the end of the carrier flash, with the same header layout as the EEPROM, so the runtime reads one format from
  two backends. Separately, give the comm module its own slot index (for example slot 8) instead of reusing slot 0. Also check whether rev C can put the EEPROM back on ch0 at an address that does not clash with the comm
  module EEPROM (0x50/0x51). The M24M01's E1/E2 pins allow 0x54/0x55 for example.
  **Decided:** the comm module stays **slot 0** (other carriers, e.g. Colibri 3 and 16, would otherwise move the
  comm slot number). Rev C puts the carrier EEPROM (U4) back on **ch0** with E1 = +3V3 and E2 = GND (rev-c netlist,
  2026-12-03): device select `1010 E2 E1 A16 R/W` = `0b101001xx`, i.e. 7-bit **0x52/0x53** (A16 selects the
  upper 64 KiB), identification page 0x5A. No clash with the comm module EEPROM (0x50/0x51, ID page 0x58), the
  HDC2010 (0x40) or the TCA6424A (0x22) on the same channel. Until rev C the
  carrier identity is **hard-coded in the firmware**, with no hardware store; replace it when rev C exists.
  **Corrected 2026-12-26:** in the released rev C, U4 is on the MCU's **main I2C bus** (SCL/SDA, in front of the
  TCA9548A), not on ch0. The addresses are the same. Checked in the schematic's netlist; hardware-reference.md §3a, §5.1.
- Q2: Which LED colour is on GPIO14 and which on GPIO15 on MCU7? **Answered 2026-12-03:** GPIO14 = red,
  GPIO15 = green.
- Q3: ~~What do the SLOT_AVAIL[4:0] straps mean?~~ Answered from the netlist: R1–R3 pull up and R4–R5 pull down, so
  the value is **7** (I/O slots only; the comm slot isn't counted).
- Q6 **(decided 2026-12-03: the comm slot is never power-cycled; rev C hard-wires it, see tasks.md T4.3)**: Is
  slot and comm power **default-on** intentional? The PWR_Xn lines are pulled up to 3V3, so every slot powers up
  before firmware runs. See carrier-rev-c-validation.md C2/P5.
- Q7: The STWD100 runs from the 5 V LDO, but the MCU drives WDI and ~WD_ENABLE at 3.3 V. Is that within the WDI input
  threshold? See carrier-rev-c-validation.md C4/P3. **Answered 2026-12-03:** it is an issue; rev C fixes it, and
  rev B keeps the watchdog disabled (F4).
- Q4: What are the MCU7 rev A fixes (commit `a0fd6bd`)? Are boards in hand built from the fixed files?
  **Answered 2026-12-03:** on MCU7 rev A the USB pair is swapped. Rev B is not made yet: rev A gets a bare-metal
  validation first (T2c.0), then rev B is ordered, and only then is MCU7 brought into Zephyr.
- Q5: Should MCUboot plus firmware updates over USB/Ethernet (MCUmgr SMP) be a requirement for the first release?
  **Answered 2026-12-03: no.** Revisit on rev C, where an update is first written to external flash.
