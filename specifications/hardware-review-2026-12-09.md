# Colibri hardware review, 2026-12-09: Comm LoRa, Comm WiFi, Comm RS485, Relay, Connect

This review adds the five boards that were not in [hardware-review-2026-12-06.md](hardware-review-2026-12-06.md).
MCU7 stays out until it has been tested on the bench.

**Method.** The same as on 2026-12-06. Each project was checked from its KiCad working tree, on a scratch copy:
- the netlist was exported;
- ERC was run with all severities;
- DRC was run with schematic parity, all severities and `--refill-zones`.

Every slot pin was compared with the **Colibri 8 rev C** netlist (tag `rev_C`), which is the carrier these modules are
for. Part data comes from the datasheets and LCSC listings named under Sources. No KiCad file was changed.

Severity tags as in the 2026-12-06 review: **High** (wrong as built), **Medium** (works, but outside a rating or
likely to fail in the field), **Low** (margin), **BOM** (assembly data), **Info**, **Design** (a decision for the
designer).

## Summary

| Board | Revision | ERC | DRC | Open |
|---|---|---|---|---|
| Comm LoRa | rev A (working tree, `1fb42cc`) | 0 | 0 | BOOT0 floating; serial-port note; no bulk capacitor; module BOM data |
| Comm WiFi | rev A (working tree, `8a3b95e`, first draft) | 0 | 0 | **I2C swapped (High)**; GPIO8 strap floating; no SPI yet |
| Comm RS485 | rev A (working tree, `c6eb72d`, first draft) | 3 errors, 1 warning | 0 | **UART crossed (High), I2C swapped (High)**; DIR floats at reset; no TVS (also on RS485I) |
| Relay | rev A (`57bbf0b`) | 0 (17 excluded) | 0 (3 excluded) | **coil polarity reversed (High), 47 pF capacitors as resistors (High)**, wrong LED part |
| Connect | rev A (working tree, `6a19312`) | 0 | 0 (1 excluded) | no I2C to the slot; UART direction |

## Re-check after the designer's fixes (same day)

All five boards were exported and checked again from their working trees, together with RS485U and RS485I for the
PSM712 change. The findings below keep their numbers; this section gives their status.

| Board | ERC | DRC | Fixed | Still open |
|---|---|---|---|---|
| Comm LoRa | 0 | 0 | BOOT0 on CTRL with R1 10 kΩ to GND; C1 10 µF at VDD (about 2 mm from pin 24) | 3.3 V pins 4/72/74; U1 MPN/LCSC (value is a placeholder, `RAK3172-xx-8-SM-xI`); serial-port note wording |
| Comm WiFi | 0 | 0 | I2C (58 = SDA); C3 10 µF added | GPIO8 pull-up (Medium), GPIO2 pull-up; SPI/ESP-Hosted wiring (Design); WROOM-02U; 3.3 V pins 4/72/74; U1 MPN/LCSC |
| Comm RS485 | 0 | 0 | UART (slot 40 → D, R → slot 42); I2C; R1 10 kΩ DIR to GND; D1 PSM712 (pins 1/2 on A/B, pin 3 on the isolated ground) | 3.3 V pins 4/72/74 |
| Relay | 22 warnings | 3 silk overlaps (new) | coil (+5 V on pin 1, Q2/D2 on pin 8); R2/R3 470 Ω (C23179); D1 XL-3216UYC-FB (C3646939) | stale ERC exclusions; one slot contact per terminal; Q1/Q2 MPN; K1 duplicate LCSC field; BAV116T-7 stock; NC terminal |
| Connect | 0 | 0 | nothing: only `.kicad_pro` changed (KiCad defaults), netlist identical | I2C to the slot; UART direction; AMS1117 output capacitor |
| RS485U | 0 | 0 (8 excluded) | two PSM712, pins 1/2 on A/B, pin 3 to GND | — |
| RS485I | 0 | 0 (4 excluded) | PSM712 added, pins 1/2 on A/B, pin 3 to GNDREF (bus side) | — |

Notes from the re-check:

- **Relay contacts.** The contacts moved from pole 5/6/7 to pole 2/3/4: a = 4, b = 3 (common), c = 2. That is the mirror
  of the old pole, so the functions are unchanged and b is still the common. Which of a/c is normally closed must still
  be confirmed against Omron's drawing and the silkscreen.
- **Relay ERC.** The 17 exclusions were made for the old K1 pin pairs and no longer match. The new warnings are
  harmless (K1's symbol pins are of type Unspecified): remove the stale exclusions and set K1's pins to Passive, or
  exclude them again.
- **Relay DRC.** D2's reference overlaps its own silkscreen outline on B.Silkscreen (3 entries). Cosmetic.
- **Comm slot pin names.** The Comm modules' slot symbol now names the UART pins from the carrier's side (pin 40
  `USART1_TXD`, pin 42 `USART1_RXD`, pin 22 `USART2_TXD`, pin 32 `USART2_RXD`). The carrier's X8 symbol still names
  them from the module's side (pin 40 `USART1_RXD`, pin 42 `USART1_TXD`). The wiring is right on all three modules,
  because KiCad connects by pin number, but the two symbols now disagree. Settle one convention and rename the other
  symbol in its next revision. The Connect/PID1 question (finding 2 under Connect) is the same decision for the I/O slot.
- **LoRa serial note.** The note now reads "USART1 is primary communication port for Colibri Runtime. USART2 is not
  connected on carrier board". That is right for the slot's USART1/USART2, but the RAK's own UART names are the other
  way round (RAK UART2 is on the slot's USART1). Suggested text: "Slot USART1 (pins 40/42) ↔ RAK3172 UART2 (PA2/PA3):
  AT commands and firmware update, used by Colibri Runtime. Slot USART2 (pins 22/32) ↔ RAK3172 UART1 (PB6/PB7):
  not connected on Colibri 8, debug only."

## Comm slot on Colibri 8 rev C (reference)

What the carrier connects on the Comm slot X8, from the rev C netlist:

| Slot pin | Signal (module's view) | Carrier side |
|---|---|---|
| 2, 4, 72, 74 | 3.3 V | carrier +3.3 V, always on |
| 8, 12, 14 | SCLK, MOSI, MISO | shared SPI bus |
| 20, 10, 61 | ~SPICS0, ~SPICS1, ~SPICS2 | AUX1 (~SLOT_CS), shared sub-selects |
| 36 | ~RESET | TCA6424A P10, held low until the firmware releases it |
| 40 | USART1_RXD (module input) | MCU USART1 TX |
| 42 | USART1_TXD (module output) | MCU USART1 RX |
| 47 | CTRL | MCU AUX4 (PB15 on MCU2/MCU6) |
| 48 | ~INT | MCU AUX3 (PB12 on MCU2/MCU6) |
| 58, 60 | I2C data, I2C clock | carrier I2C channel 0 (TCA6424A, HDC2010, Comm module EEPROM) |

**Not connected on the carrier:** USART2 (22, 32), BOOT0 (50), SWD (6, 16), SWO (38), USB (3, 5), VBAT (74 is 3.3 V,
not VBAT, on the carrier). A Comm module can only be reached over SPI, USART1, I2C, ~RESET, CTRL and ~INT.

The Comm Ethernet module selects its SPI device with OR(~SPICS0, ~SPICS1, ~SPICS2) through a 74LVC1G332. Comm LoRa does
the same. Every Comm module with an SPI device should keep that convention.

## Comm LoRa rev A

**What it is.** A RAK3172 module (STM32WLE5CC: Cortex-M4 and an SX126x-class LoRa radio in one chip), an M24M01 EEPROM
and a 74LVC1G332 chip-select gate. The LoRaWAN stack runs on the RAK3172.

### The serial ports (the confusing note)

The note on the schematic says: *"RAK3172's UART2 is reserved (default from factory) for AT Commands and firmware updates.
USART1 is primary communication port for Colibri Runtime. USART2 is not connected on carrier board, as it is used for
debugging output."* It mixes the RAK's port names with the slot's port names. What the netlist actually does:

| RAK3172 port | RAK pins | Slot pins | On Colibri 8 rev C |
|---|---|---|---|
| UART2 (PA2 TX, PA3 RX): AT commands and firmware update | 2, 1 | 42 (USART1_TXD), 40 (USART1_RXD) | **connected to the MCU's USART1** |
| UART1 (PB6 TX, PB7 RX): "custom mode" in RUI3 | 4, 5 | 32 (USART2_TXD), 22 (USART2_RXD) | not connected |

So **the carrier talks to the RAK's UART2**, the port that the stock RUI3 firmware uses for AT commands and that
RAKwireless uses for firmware updates ("Firmware updates are done via UART2 pins", quick start). That is the right choice,
and the directions are correct (RAK TX → slot pin 42 → MCU RX). The RAK's UART1 goes to slot pins that no carrier
connects, so it is unused. Nothing needs to change in the circuit. The note should say this instead:

> The carrier's USART1 (slot pins 40/42) goes to the RAK3172's UART2 (PA2/PA3), its AT-command and firmware-update port.
> The RAK3172's UART1 (PB6/PB7) goes to slot pins 22/32, which Colibri 8 does not connect.

The net names `UART1_TXD`/`UART2_TXD` follow the RAK's port numbers while the slot pins follow the slot's. Renaming them
`RAK_UART2_TX` etc. would avoid the next confusion.

### What we need to do

1. **Hardware, Medium: BOOT0 (RAK pin 21) is floating.** It goes only to slot pin 50, which the carrier does not connect.
   The RAK3172 datasheet says only "Boot0 mode enable pin - high active", nothing about an internal pull-down, so a
   floating BOOT0 is a gamble at every reset. **Connect BOOT0 to CTRL (slot pin 47) and add a 10 kΩ pull-down.** CTRL is
   unused on this module. The MCU can then start the STM32WL's ROM bootloader by holding CTRL high while it releases
   ~RESET, and reload the RAK3172 over the same UART even if its firmware is broken. Check in ST AN2606 that the STM32WL
   ROM bootloader listens on USART2 (PA2/PA3).
2. **Hardware, Low: supply.** The only capacitors on the board are C15 and C16, 100 nF on +3V3. Add a **10 µF ceramic
   from +3V3 (RAK pin 24, VDD) to GND**, next to the module. The RAK3172 draws 87 mA at 20 dBm in bursts of up to a few
   seconds (SF12 uplink), and the nearest bulk capacitance is on the carrier, at the far end of the slot connector. Also
   connect slot pins 4, 72 and 74 to +3V3; only pin 2 is used now. The carrier has +3V3 on all four. The module's slot
   symbol still calls pin 74 `VBAT`, an older name, so tying it to +3V3 is safe.
3. **BOM:** U1 has no MPN or LCSC number. Regional variants don't need different boards or BOMs. RAKwireless builds
   the high-band RAK3172 (EU868, US915, AU915, KR920, AS923-1..4, IN865, RU864) as one piece of hardware. The `-8-`
   and `-9-` order codes differ only in the certification label (CE/UKCA vs FCC/IC), and the region is a firmware
   setting (`AT+BAND`). Only EU433 and CN470 need the low-band RAK3172(L), a different module. The RF pad (pin 12) is
   not connected, so the module must be the **IPEX variant (`-I`)**: RAK3172-8-SM-I for CE markets, and
   RAK3172-9-SM-I (LCSC C19723905) for FCC markets. Put one in the BOM and order the other per market. The -T/-TE
   variants have a TCXO, which matters for long LoRaWAN downlink windows at high spreading factors. The antenna does
   differ by region: an 868 MHz or a 915 MHz antenna, or one wideband 860-930 MHz antenna for both. RAKwireless warns
   that powering the module without an antenna on the IPEX connector can damage the RF stage, so the antenna and its
   pigtail are part of the product.
4. **Info:** the RAK's SPI1 (PA4-PA7, behind the 74LVC1G332) and I2C (PA11/PA12, on the carrier's I2C channel 0) are
   connected to the slot. The stock firmware doesn't use them. Any custom RAK firmware must keep PA6 (MISO) high-impedance
   unless selected, and must never act as an I2C controller, or it will disturb the carrier flash, the I/O slots and the
   TCA6424A.
5. **Info:** SWD (RAK pins 7/8) reaches slot pins 6/16, which the carrier does not connect. Custom firmware has to be
   loaded through the UART (bootloader) or through test pads.
6. **Firmware, recommended first step:** keep the stock RUI3 firmware and write a Colibri Runtime driver that speaks its
   AT commands on USART1 (join OTAA, send, receive, link check). The certified LoRaWAN stack stays in the module. Zephyr's
   own LoRaWAN subsystem drives an SX126x radio from the host and doesn't fit a module that runs its own stack. A later
   option is our own firmware on the RAK3172 (Zephyr has a `rak3172` board) speaking a Colibri protocol over the same UART.
7. **Info:** ~INT is unused. A RAK GPIO (e.g. PA0) on ~INT would let custom firmware wake the host on a downlink. The stock
   AT firmware has no use for it, so this is optional.

## Comm WiFi rev A (first draft)

**What it is.** An ESP32-C3-WROOM-02 with its UART0 (IO20 RX, IO21 TX) on the slot's USART1, EN on ~RESET, IO9 (boot
strap) on CTRL with a 10 kΩ pull-up, and the M24M01 EEPROM.

1. **High: the EEPROM's I2C lines are swapped at the slot.** Slot pin 58 (I2C data) is on net `/SCL0` and pin 60 (I2C clock)
   on `/SDA0`, and the EEPROM's SDA is on `/SDA0`. The EEPROM sits on the carrier's clock line. Comm Ethernet and Comm
   LoRa have it right (58 = SDA).
2. **Medium: GPIO8 is floating.** Download boot needs GPIO9 = 0 **and GPIO8 = 1** (Espressif boot-mode table), and GPIO8
   has no pull at reset ("Floating", module datasheet table 4-1). Without a pull-up, entering the UART download mode with
   CTRL is not reliable. Add 10 kΩ to 3.3 V on GPIO8. Espressif also recommends a pull-up on GPIO2 "due to glitches".
3. **Info:** the UART directions are right (slot 40 → IO20 RX, IO21 TX → slot 42), and EN on ~RESET is fine: the
   TCA6424A drives it and holds it low until the firmware releases it.
4. **Low:** connect slot pins 4, 72 and 74 to +3V3 too. The ESP32-C3 draws several hundred mA in TX bursts, which is a
   lot for one M.2 contact.

### Connection options (Design)

The workspace direction is that WiFi appears as a real Zephyr network interface, not as offloaded AT sockets, so that TLS
and sockets behave as on Ethernet. The two ways to connect:

| Option | Host link | Zephyr support (v4.4 in this workspace) | Fits the direction? |
|---|---|---|---|
| ESP-AT | UART | `drivers/wifi/esp_at` | No: socket offload, TLS on the ESP |
| **ESP-Hosted** | **SPI + reset + handshake + data-ready** | **`drivers/wifi/esp_hosted`** (`espressif,esp-hosted`) | **Yes: a network interface, Zephyr's own IP stack and TLS** |

Zephyr's ESP-Hosted driver is used by the Arduino Portenta C33 (`boards/arduino/portenta_c33`), which has **an ESP32-C3**:
SPI at 5 MHz, and `reset-gpios`, `handshake-gpios` and `dataready-gpios`. That is a working reference for exactly this
chip, so I recommend staying with the ESP32-C3.

The Comm slot has exactly what ESP-Hosted needs:

| ESP-Hosted signal | Slot | ESP32-C3 |
|---|---|---|
| SCLK, MOSI, MISO | 8, 12, 14 | the ESP-Hosted SPI pins (set in the slave firmware's menuconfig) |
| CS | OR(~SPICS0, ~SPICS1, ~SPICS2) through a 74LVC1G332, as on Comm Ethernet/LoRa | CS input |
| reset | ~RESET (36), TCA6424A P10 | EN |
| handshake | ~INT (48), MCU AUX3 | a free GPIO |
| data-ready | CTRL (47), MCU AUX4 | **GPIO9** (see below) |
| console and recovery | USART1 (40, 42) | UART0 (IO20/IO21), keep as now |
| EEPROM | I2C (58, 60) | not connected to the ESP |

**CTRL can do two jobs.** GPIO9 is the boot strap and is free after reset. In normal operation the host reads CTRL as an
input, the 10 kΩ pull-up gives SPI boot, and after boot the ESP drives GPIO9 as data-ready. To reload the ESP firmware, the
host drives CTRL low while it holds ~RESET low, releases ~RESET, and the ESP starts in UART download mode on USART1. The
two never drive the line at the same time, because the ESP is in reset whenever the host drives it. ESP-Hosted can also
update the ESP firmware over SPI from the host (OTA), so the UART path is only for recovery and production.

**Antenna, Design:** the WROOM-02 has a PCB antenna, and the module sits in a DIN-rail cabinet, often a metal one. The
**ESP32-C3-WROOM-02U** is the same module with a connector for an external antenna (module datasheet v1.7). I recommend
the 02U, or a footprint that takes both.

**Alternatives:** the ESP32-C6 (WiFi 6 on 2.4 GHz, also Thread/Zigbee) and the ESP32-C5 (dual band 2.4/5 GHz) are both
supported by ESP-Hosted. Neither is used with Zephyr's driver in the tree yet, so they would carry more firmware risk for
little gain in building automation. 5 GHz may be worth it later in office buildings with crowded 2.4 GHz.

**BOM:** U1 has no MPN or LCSC number.

## Comm RS485 rev A (first draft)

**What it is.** A TI ISOW1432 (isolated RS-485 transceiver with an integrated isolated DC-DC), wired half duplex as on
RS485I, a 3-pole terminal (isolated GND, A, B) and the M24M01 EEPROM. DE and ~RE are tied together on CTRL. Purpose: Colibri
as a **Modbus RTU slave** (and BACnet MS/TP or other RS-485 protocols) towards a BMS or SCADA. Colibri as a Modbus
**master**, e.g. for remote I/O, uses the RS485I/RS485U I/O modules.

1. **High: the UART is crossed.** The driver input D (pin 2) is on slot pin 42 (USART1_TXD, the module's output), and the
   receiver output R (pin 4) is on slot pin 40, which the carrier's MCU drives with its TX. As built, R and the MCU's TX
   drive the same line, and nothing drives D. ERC reports both (`pin_not_driven` on D, `Output and Output` on R and X1
   pin 40). **Swap them: D to slot pin 40, R to slot pin 42.**
2. **High: the I2C lines are swapped**, exactly as on Comm WiFi (slot 58 on `/SCL0`, 60 on `/SDA0`).
3. **Medium: DIR floats while the MCU is in reset.** CTRL is an MCU GPIO (AUX4), which is an input from reset until the
   firmware configures it. DE/~RE then float, and the module may transmit or hold the bus. On a Modbus bus with other
   devices this disturbs the whole bus at every Colibri reset. **Add 10 kΩ from DIR to GNDD** (receive by default).
4. **Medium: no surge protection on A/B.** A building's RS-485 bus is long and exposed. The ISOW1432 has IEC 61000-4-2
   ESD protection on its bus pins (±8 kV contact), but no IEC 61000-4-5 surge or 61000-4-4 burst rating. Its bus pins
   are rated −12 V to +15 V absolute maximum. Add **one PSM712** (SOT-23, A and B to GND2), on the bus side of the
   barrier and close to the terminal block: pin 3 (common) to GND2, pin 1 to A, pin 2 to B. **RS485U wires its four
   PSM712 the other way round** (pins 1 and 2 to GND, pin 3 to the line), so each element is reversed. It conducts at
   about +7.5 V and −13 V instead of −7.5 V and +13 V: normal 0-3.3 V signalling is unaffected, but a positive
   common-mode offset above about 7 V is clamped, and negative surges clamp above the transceiver's rating. Fix it in
   RS485U's next revision, with one PSM712 per A/B pair: two parts instead of four. The PSM712 is the usual RS-485 TVS, because
   its standoff is asymmetric: −7 V / +12 V, the RS-485 common-mode range, so it never conducts on a valid bus. The
   isolation barrier takes common-mode surges against earth (10 kV peak surge isolation); the TVS takes surges between
   the lines and from either line to GND2. Its clamping voltage at full pulse current is above the ISOW1432's
   absolute maximum. ProTek's revisions disagree on the figures, so take them from the current datasheet. For
   installations that need IEC 61000-4-5 at 1 kV or more, TI's guidance adds 10 Ω pulse-rated series resistors (or
   TBU devices) between the TVS and the transceiver. The same applies to **RS485I**, which has no TVS on its bus side:
   add a PSM712 there in its next revision.
5. **Info: termination and bias** are the installer's responsibility and are documented in the installation notes,
   not fitted on the module.
6. **Info:** the ISOW1432 is wired as RS485I after its 12-08 fixes: MODE to GND2 (3.3 V bus side), EN/FLT open (internal
   pull-up, converter on), ferrite beads between the isolated supply and its return as TI recommends, and Y/A and Z/B
   joined.
7. **Info, firmware:** CTRL (PB15 on MCU2/MCU6) is not a USART driver-enable pin, so the firmware switches DE in software
   from the transmit-complete interrupt. That is fine for Modbus RTU, and needs care for BACnet MS/TP turnaround times.
8. **Supply:** the ISOW1432 had 16 parts in stock at about $140 each at LCSC (2026-12-06 review, RS485I). Check
   availability before committing to it on a second board.
9. **ERC clean-up:** a PWR_FLAG on the GND output of X1 (error), and a `GND1` label on the GNDD net (warning).

## Relay rev A (formerly "Fallback")

**What it is.** An Omron G6K-2F-Y DPDT signal relay with a 5 V coil, one pole of which (pins 5/6/7) goes to terminals
a/b/c, switched by a PCA9536 through an AO3400A, with an indicator LED driven from the same PCA9536 output by a second
AO3400A.

1. **High: the coil polarity is reversed.** The G6K coil is polarized: the datasheet's terminal arrangement (top view)
   marks **pin 1 "+" and pin 8 "−"** and says "Check carefully the coil polarity of the Relay". The schematic puts +5 V on
   pin 8 and switches pin 1 to ground with Q2. The footprint's pads follow Omron's numbering (1-4 in one row with the
   orientation mark at pad 1, 8 opposite 1), so the relay is driven backwards and will not switch. **Swap K1 pins 1 and 8
   in the schematic**, so that +5 V goes to pin 1, and Q2 and the anode of D2 go to pin 8.
2. **High, BOM: R2 and R3 are LCSC C1671**, the Samsung 47 pF C0G capacitor (CL10C470JB8NNNC), the same mistake that was
   fixed on DIU and DII on 12-07. R3 is the gate resistor of Q2, so the relay transistor would never turn on; R2 is the LED
   series resistor, so the LED would never light. Use C23179 (0603WAF4700T5E, 470 Ω).
3. **Medium: the LED is the wrong part, and that is why it may face the wrong way.** D1 is LCSC C3646935,
   XINGLIGHT **XL-3216UWC-FB**, a white, ordinary top-emitting LED, while the value says "Yellow". It is mounted on the
   bottom on the `LED_1206_Reverse` footprint, which is meant for a reverse-mount LED shining through the board. As built,
   it would shine into the PCB. Every released module now uses **C3646939, XL-3216UYC-FB**, a yellow reverse-mount LED.
   Use that part. The electrical polarity is right: the anode is on +3V3 and the cathode goes through R2 to Q1. The
   footprint, its side (bottom) and its pad assignment are the same as on the released SSR.
4. **BOM:** Q1 and Q2 have no MPN (AO3400A, C20917, as elsewhere). D2 (BAV116T-7, C526441) is out of stock at LCSC.
   K1 has a duplicate `LCSC Part` field next to `LCSC`.
5. **Low:** each terminal uses one of its three slot contacts (a on 65, b on 67, c on 41). The relay carries 2 A. Use all
   three contacts per terminal, as the other output modules do.
6. **Info, ratings for the site and the wiki** (G6K datasheet): rated load **0.3 A at 125 VAC, 1 A at 30 VDC** (resistive),
   carry current 2 A, maximum 125 VAC / 60 VDC and 1 A. Coil: 5 VDC, 21.1 mA, 237 Ω. Terminal b is the common (pin 6); the
   datasheet drawing shows 3 and 6 as the commons. Confirm which of a and c is normally closed against the silkscreen.
7. **Info:** the PCA9536's IO0 has an internal pull-up of about 100 kΩ at power-up, against R1 (10 kΩ) to GND: about
   0.3 V at the gates, so the relay and the LED stay off until the firmware drives IO0. The EEPROM's ~WC is open, which the
   M24M01 reads as low (write enabled); the other modules tie it to GND.

## Connect rev A (production programmer)

**What it is.** A USB programmer for the STM32C071 on DIU, DII, RS485I, RS485U and PID1. An STM32F103CB in the ST-Link V2
pin arrangement (SWCLK on PA5/PB13, SWDIO on PB14 and through 100 Ω from PB12, target reset on PB0, the target UART on
PA2/PA3, a two-color LED on PA9), USB-C with software re-enumeration (Q1), an AMS1117-3.3 from VBUS, and an I/O slot
socket (LOTES APCI0108) for the module. SWCLK, SWDIO and ~RESET go to slot pins 22, 32 and 52, which matches all five
modules.

1. **Medium, Design: no I2C to the slot.** Slot pins 58/60 are not connected, so Connect cannot write the module's
   EEPROM: identity, channel descriptor, driver binary and calibration. Production then needs a second station (a Colibri
   8 running the EEPROM service). PB6/PB7 (I2C1) are free on the STM32F103. With two pull-ups (e.g. 4.7 kΩ to 3.3 V) to
   pins 58/60, **one station can program every I/O module**: firmware and EEPROM on the STM32C071 modules, and EEPROM only
   on all the others (AIC, AIV, AQV, SSR, …).
2. **Medium: the UART is crossed for most modules.** Connect's TX (PA2) goes to slot pin 59 (UART_TX) and its RX to pin
   61. DII, DIU and RS485I put their own TX on pin 59 too, so two transmitters face each other; only PID1 (TX on pin 61)
   matches. The slot has never had a defined direction. **Decide it once, from the module's side** (pin 59 = module TX, as
   most modules have it), then swap Connect's two lines and PID1's. SWD flashing does not need the UART, so this does not
   block production.
3. **Low:** the AMS1117's datasheet asks for a 22 µF tantalum output capacitor for stability, and C5 is a 10 µF ceramic.
   Most AMS1117s work with it, but it is worth checking on the prototype.
4. **Low:** no ESD protection on USB D+/D−. For a bench tool this is acceptable.
5. **Info:** the target gets 3.3 V and 5 V from Connect (not 12 V), which is enough to program the modules.
6. **Info, firmware:** the pinout is the ST-Link V2 clone layout. ST's own firmware is not licensed for third-party
   hardware. Black Magic Probe has a `stlink` platform for this layout (a GDB server and the UART on USB). Check that the
   version you use supports the STM32C0.
7. **Info:** Connect has an I/O slot socket, so it cannot program Comm modules. The Comm LoRa firmware is loaded through
   its UART (see Comm LoRa).

## Sources

- Colibri 8 rev C netlist, tag `rev_C` in `colibri_8`.
- RAK3172 datasheet and quick start: <https://docs.rakwireless.com/product-categories/wisduo/rak3172-module/datasheet/>,
  <https://docs.rakwireless.com/product-categories/wisduo/rak3172-module/quickstart/>
- ESP32-C3-WROOM-02/02U datasheet v1.7: <https://documentation.espressif.com/esp32-c3-wroom-02_datasheet_en.pdf>
- ESP32-C3 hardware design guidelines, schematic checklist:
  <https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html>
- Zephyr v4.4: `drivers/wifi/esp_hosted`, `dts/bindings/wifi/espressif,esp-hosted.yaml`,
  `boards/arduino/portenta_c33/arduino_portenta_c33.dts`, `boards/rakwireless/rak3172`.
- RAKwireless forum, "Does it matter which region of the RAK3172 I buy?":
  <https://forum.rakwireless.com/t/does-it-matter-which-region-of-the-rak3172-i-buy/8615>; store page
  <https://store.rakwireless.com/products/wisduo-lpwan-module-rak3172>
- ProTek PSM712 datasheet (revisions disagree on clamping figures; use the current one from protekdevices.com).
- Omron G6K datasheet: <https://omronfs.omron.com/en_US/ecb/products/pdf/en-g6k.pdf>
- TI ISOW1432 datasheet: <https://www.ti.com/lit/ds/symlink/isow1432.pdf>
- LCSC listings: C3646935, C3646939, C47190, C526441, C1671, C43368, C19723905.
