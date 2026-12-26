# Hardware reference

Extracted from the KiCad netlists on 2026-11-29. The connector pin numbers are M.2 Key E edge pins. Colibri uses
the M.2 Key E edge but **not** the M.2 signal assignment, so never plug a Colibri module into other M.2 hardware.

Sources: `colibri_mcu2` (rev C), `colibri_mcu6` (rev A and B), `colibri_mcu7` (rev A),
`colibri_8` @ `78a1a61` (rev B) and @ `5ba04d8` (rev C as of 2026-12-08), `colibri_comm_ethernet` (rev A and B).

Updated 2026-12-08 from the released netlists: section 3a (rev C), MCU6 rev B and Comm Ethernet rev B.

## 1. MCU module connector

**MCU2 and MCU6 use identical STM32 port pins** (the same LQFP-64/VFQFPN-68 pin function). An STM32 port
therefore only changes the SoC, the clocks, the DMA and the USB peripheral, never the pin map.

| Pin | Signal | STM32 modules (MCU2/6) | MCU7 (RP2350A) | Colibri 8 rev B usage |
|----:|--------|--------------------------|----------------|-----------------------|
| 3 | USB_D+ | PA12 (USB FS) | USB_DP (via series R) | USB-C (J1/J4) through TPD4EUSB30 ESD |
| 5 | USB_D− | PA11 | USB_DM | USB-C |
| 6 | SWCLK | PA14 | SWCLK | J2 debug header |
| 16 | SWDIO | PA13 | SWDIO | J2 |
| 38 | SWO | PB3 | — (not connected) | J2 |
| 8 | SCLK | PA5, SPI1_SCK AF5 | GPIO10, SPI1_SCK | shared SPI bus: carrier flash, slots X1–X7, comm X8 |
| 12 | MOSI | PA7, SPI1_MOSI AF5 | GPIO11, SPI1_TX | shared SPI |
| 14 | MISO | PA6, SPI1_MISO AF5 | GPIO8, SPI1_RX | shared SPI |
| 10 | ~SPICS1 | PA4 | GPIO9 | bussed to all slots (CS1) and to the carrier-flash and comm OR gates |
| 61 | ~SPICS2 | PA8 | GPIO7 | bussed to all slots (CS2) and to the carrier-flash and comm OR gates |
| 58 | I2C_DATA | PB7, I2C1_SDA AF4 | GPIO16, I2C0_SDA | TCA9548A upstream |
| 60 | I2C_CLK | PB6, I2C1_SCL AF4 | GPIO17, I2C0_SCL | TCA9548A upstream |
| 42 | USART1_TXD | PA9, USART1_TX AF7 | GPIO20, UART1_TX | → comm slot RXD (crossed) |
| 40 | USART1_RXD | PA10, USART1_RX AF7 | GPIO21, UART1_RX | ← comm slot TXD |
| 32 | USART2_TXD | PA2, USART2_TX AF7 | GPIO12, UART0_TX | J2 debug header (console) |
| 22 | USART2_RXD | PA3, USART2_RX AF7 | GPIO13, UART0_RX | J2 |
| 47 | AUX1 | PB8 | GPIO22 | **~WD_ENABLE** of the STWD100 (pulled up, so disabled by default) |
| 20 | AUX2 | PB10 | GPIO23 | **WD_KICK** (STWD100 WDI) |
| 65 | AUX3 | PB12 | GPIO24 | **~COMM_INT** (comm slot pin 48) |
| 67 | AUX4 | PB15 | GPIO25 | **COMM_CTRL** (comm slot pin 47) |
| 48 | LED_STATUS | PB5, TIM3_CH2 AF2 | GPIO6 (PIO) | WS2812B chain through a 2N7002 (**inverting**) |
| 53 | ~IO_RESET | PA15 | GPIO18 | resets TCA9548A and TCA6424A, so it must be driven high early |
| 36 | ~MCU_RESET | NRST | RUN | reset button SW1 and J2 pin 8 (debug probe reset), diode-ORed |
| 50 | BOOT0 | BOOT0 | via Q1 (inverted) to QSPI_SS = BOOTSEL | SW3 |
| 34 | SLOT_AVAIL_0 | PC4 | GPIO0 | carrier strap (R1) |
| 70 | SLOT_AVAIL_1 | PC5 | GPIO1 | strap (R2) |
| 68 | SLOT_AVAIL_2 | PC6 | GPIO2 | strap (R3) |
| 66 | SLOT_AVAIL_3 | PC7 | GPIO3 | strap (R4) |
| 64 | SLOT_AVAIL_4 | PC9 | GPIO4 | strap (R5) |
| 2, 4, 72 | 3.3V | supply | supply | |
| 74 | VBAT | not connected on any module | | |
| 9, 11, 13, … | RESERVED | not connected | | |

The pin assignments for the MCU7 RP2350 GPIOs were checked against the RP2350 function table. All of them are
the native function for that pin (SPI1, I2C0, UART0, UART1), so no PIO is needed except for WS2812.

## 2. On-module resources (not on the connector)

### STM32 modules (MCU2, MCU6)

| Resource | Pin(s) | Notes |
|----------|--------|-------|
| W25Q128JVSIQ 16 MB NOR | SPI1 (shared with carrier bus), ~CS = **PB2**, ~HOLD/~RESET = **PB0**, ~WP = **PB1** | The MCU's local storage, `/mcu` LittleFS. |
| Dual LED (red/green) | **PB13**, **PB14**, active high | Green = PB14, red = PB13 (confirmed on MCU6). |
| HSE | PH0/PH1, **16 MHz** | |
| LSE 32.768 kHz | PC14/PC15 | MCU2, and MCU6 **from rev B**. MCU6 rev A has no LSE, so its RTC must run from LSI. |
| Free pins | MCU2: PA0, PA1, PB4, PC0–PC3, PC8, PC10–PC12, PC13, PD2. MCU6: PA0, PA1, PB4, PB9, PC0, PC1, PC10–PC12, PD2, and on rev A also PC14, PC15 | Not used on the board (netlists, 2026-12-03). |

### MCU6 specific (STM32H735RGV6)

- Core supply: VLXSMPS → 2.2 µH (L2) → VFBSMPS, which is tied to the VCAP pins, so the **SMPS feeds VCORE**. The
  devicetree `&pwr` power-supply setting **must** match this. A wrong value bricks the part until you connect
  under reset. See finding F5.
- USB on PA11/PA12 is OTG_HS through its embedded full-speed PHY.
- The memory is split across DTCM (128 kB), AXI SRAM (320 kB), SRAM1/2/4 and ITCM (64 kB). The D-cache matters for DMA.

### MCU7 specific (RP2350A, QFN-60)

| Resource | Pin(s) | Notes |
|----------|--------|-------|
| W25Q128JVSIQ 16 MB | **QSPI** (SCLK, SD0–3, SS) | This is the **boot/XIP flash**. Code, LittleFS and settings all share it. It is **not** on the Colibri SPI bus. |
| Dual LED | **GPIO14**, **GPIO15** | Same LED footprint wiring as PB13/PB14 on the STM32 modules, so GPIO14 is probably red and GPIO15 green. Verify on hardware. |
| Crystal | XIN/XOUT, **12 MHz** | Standard for the RP2350. |
| BOOT0 → BOOTSEL | Q1 (AO3400A) pulls QSPI_SS low when BOOT0 is high | BOOT0 therefore behaves the same way as on the STM32 modules. |
| Free pins | GPIO5, GPIO19, GPIO26–29 (ADC0–3) | |
| SWO | none | |

## 3. Colibri 8 rev B carrier

Changes from rev A, from a netlist diff of `58463d8` (rev A as fabricated) against `78a1a61` (rev B).
`aaf6597` is the rev A errata fix in between.

| Area | Rev A | Rev B | Software impact |
|------|-------|-------|-----------------|
| Carrier EEPROM | M24M01 @0x50 on ch0 | **removed** (unintentional, restored in rev C) | carrier identity has no home (Q1) |
| RS-485 | isolated ISOW14x2 + IO8 terminal. As fabricated it sat on USART2 with DE/RE on AUX3/AUX4; the errata fix `aaf6597` moved it to USART1 with DE and /RE both on AUX4 | **removed**, moved to a comm module | Modbus pins in the runtime |
| Comm slot X8 | — | new: SPI, ch0 I2C, USART1 (crossed), ~INT = AUX3, CTRL = AUX4, switched 3.3 V | new comm shield |
| TCA6424A P00 / P10 | unconnected | comm slot power (via Q27 → Q25) / comm slot ~RESET | index 0 and 8 now mean the comm slot |
| Carrier flash ~CS | P20 directly | `OR(P20, ~SPICS1, ~SPICS2)` through 74LVC1G332 | F1 conflict with the W5500, SPICS1/2 must be low |
| AUX3 / AUX4 | RS-485 control | ~COMM_INT / COMM_CTRL | |
| USART1 / USART2 | (errata-fixed) USART1 → RS-485, USART2 → J2 | USART1 → comm slot, USART2 → J2 only | console stays on USART2 |
| WS2812 chain | 8 LEDs, D16 first | **9 LEDs, new D32 inserted first** | chain-length 9, **every old index shifts by +1** |
| Watchdog output | WDO wired directly to buck EN | WDO buffered through two 2N7002 (Q24, Q23), same polarity | none |
| Watchdog supply | AP7387 LDO pinout mismatch | fixed (in `aaf6597`) | none |
| J2 debug header | pin 2 → 3.3 V through JP1 | also pin 1 → 5 V through D29 + JP2 | the board can be powered from the probe |
| Slot power gate driver | 2N7002 | AO3400A (same circuit) | none |
| Input bulk caps | 2× 1000 µF/100 V | 4× 220 µF/100 V | none |
| I/O slot connector | — | unchanged (net renames only) | none |

The STWD100 watchdog, HDC2010, TCA9548A, slot-count straps and reset circuit are electrically unchanged.

### I2C topology

```
MCU I2C ── TCA9548A @0x70 (~RESET = ~IO_RESET)
            ├─ ch0: carrier local + comm slot X8
            │     ├─ TCA6424A  @0x22  I/O expander
            │     ├─ HDC2010   @0x40  temperature/humidity (~INT not connected)
            │     └─ [comm module EEPROM M24M01 @0x50/0x51, only when a comm module is fitted]
            ├─ ch1: I/O slot X1 (module EEPROM @0x50)
            ├─ …
            └─ ch7: I/O slot X7
```

**There is no carrier EEPROM on rev B.** The current overlay's `eeprom0` on ch0 is now the comm module's EEPROM.

### TCA6424A @0x22 (on ch0)

Zephyr index = `8*port + bit`.

| Port pins | Zephyr idx | Net | Function |
|-----------|-----------|-----|----------|
| P00 | 0 | PWR_X0 | Comm slot X8 3.3 V power enable (active high) |
| P01–P07 | 1–7 | PWR_X1..X7 | I/O slot X1–X7 power enable (3.3 V and 5 V switched together, active high) |
| P10 | 8 | RST_X0 | Comm slot X8 ~RESET (pin 36), active low |
| P11–P17 | 9–15 | RST_X1..X7 | I/O slot ~RESET (slot pin 52), active low |
| P20 | 16 | CS_EN0 | Input to the **carrier-flash OR gate (U3)** and to the comm slot **~SPICS0** (pin 20) |
| P21–P27 | 17–23 | CS_EN1..7 | ~SS of I/O slots X1–X7 (slot pin 9) |
| ~INT | — | not connected | |

### SPI chip-select scheme

| Device | Effective ~CS |
|--------|---------------|
| MCU-local flash | PB2 (on the module) |
| Carrier flash W25Q128 (U5) | `OR(CS_EN0, ~SPICS1, ~SPICS2)` through 74LVC1G332 U3. It is selected only when all three are low. /HOLD and /WP are unconnected; this is safe only while the QE bit is 1, which is the factory default for the -IQ suffix. |
| I/O slot Xn | slot ~SS = CS_EN*n* (TCA6424A), with ~CS1 = ~SPICS1 and ~CS2 = ~SPICS2 bussed to all slots as sub-select bits decoded on the module |
| Comm module X8 | slot ~SPICS0 = CS_EN0, ~SPICS1, ~SPICS2. The Ethernet module ORs all three, see section 4. |

**The carrier flash and the W5500 decode the same three signals. See finding F1.**

### Other carrier functions

| Function | Hardware | MCU signal |
|----------|----------|------------|
| Power input | J3: pin 2 → fuse F1 → G → **single diode D1** → Vin. Pin 1 = **G0 = board GND** (R7 = 0 Ω). G and G0 are passed to every slot. AC input is half-wave by design, because G0 is grounded externally in HVAC installs and **a bridge rectifier would short the transformer**. Vin feeds the TPS54560 (→ +5 V), which feeds the TPS563201 (→ +3V3) and the LMR62014 boost (→ +12 V), plus the AP7387-50 (5 V, watchdog only). Sizing: carrier-rev-c-validation.md §4.1. | — |
| Status LEDs | 9× WS2812B. Chain order: D32 first, then D16 … D23. | LED_STATUS through an inverting 2N7002 (Q22), hence `PWM_POLARITY_INVERTED`. DIN is pulled up to +5 V by R75 = 10 k only, so its rising edge reaches V_IH (3.5 V) about 0.4–0.6 µs late: the standard 375 ns T0H is lost, and the high times must be stretched (MCU7: 750/1250 ns at 500 kbit/s, verified 2026-12-10). Rev C: 2.2 k. |
| External watchdog | STWD100NYWY3F (U10). ~EN has a pull-up. WDO does **not** reset the MCU: through Q24/Q23 it pulls EN of the main buck (TPS54560, U9) low, which **power-cycles the whole board**, slots included. SW2 does the same by hand. | AUX1 = ~WD_ENABLE, AUX2 = WD_KICK |
| Comm slot interrupt | — | AUX3 = ~COMM_INT |
| Comm slot control | — | AUX4 = COMM_CTRL (module defined, for example DE on RS-485) |
| Comm UART | — | USART1 (MCU TX → slot RXD) |
| Debug | J2 2×5 header: SWD, SWO, USART2 | |
| USB | USB-C receptacle | USB_D± |
| Slot I/O | 4 screw terminals per slot (a/b/c/d), with G, G0, +12 V, +5 V and 3.3 V on the slot connector | |

## 3a. Colibri 8 rev C (as of 2026-12-08, not built yet)

Source: the netlist of `colibri_8` @ `5ba04d8` (formerly tag `rev_C`, removed 2026-12-10). Only the differences from rev B
are listed. Since then, the Comm slot pinout has changed (~SPICS2 on pin 32, UART on 59/61): see
[hardware-review-2026-12-09.md](hardware-review-2026-12-09.md).

| Function | Rev B | Rev C |
|----------|-------|-------|
| AUX1 (connector pin 47) | ~WD_ENABLE | **`~SLOT_CS`**: input to the carrier-flash OR gate U3 and comm slot ~SPICS0 (X8.20). 10 k pull-up (R111). |
| AUX2 (connector pin 20) | WD_KICK | WD_KICK, now with a 10 k pull-down (R13) |
| TCA6424A P20 (idx 16) | CS_EN0 | **~WD_ENABLE** (STWD100 ~EN) through 220 Ω (R10), with 10 k to +3V3 (R84) and 10 µF (C3) on the STWD100 side, so disabled by default |
| TCA6424A P21–P27 | CS_EN1–7, floating | CS_EN1–7 with 10 k pull-ups (R104–R110) |
| TCA6424A P00 (comm power) | pull-up, Q27 → Q25, default **on** | **not connected**: the comm slot X8 3.3 V is hard-wired to +3V3 |
| TCA6424A P01–P07 (slot power) | pull-ups, default on | 10 k pull-downs, active high, default **off** |
| TCA6424A P10 (comm ~RESET) | floating | 10 k pull-down (R126): the comm module is held in reset until firmware releases it |
| TCA6424A P11–P17 (slot ~RESET) | floating | 10 k pull-downs (R97–R103): slots are held in reset. Enable PWR_Xn first, then release RST_Xn. |
| Carrier flash ~CS | `OR(CS_EN0, ~SPICS1, ~SPICS2)` | `OR(~SLOT_CS, ~SPICS1, NOT ~SPICS2)` (U12, U3): selected by AUX1 low + SPICS1 low + **SPICS2 high**. Pull-ups on /CS (R95), /WP (R112) and /HOLD (R96). |
| Comm slot (W5500) select | `OR(CS_EN0, ~SPICS1, ~SPICS2)`, same as the flash (F1) | `OR(~SLOT_CS, ~SPICS1, ~SPICS2)`: AUX1 low + both SPICS low. Never coincides with the flash. |
| SPI series resistors | none | 22 Ω in SCLK (R14) and MOSI (R17), near X0 |
| Carrier EEPROM | none | M24M01 (U4) on the **MCU's main I2C bus, in front of the TCA9548A** (not on ch0), E1 high, E2 low: **0x52/0x53** |
| Slot I2C pull-ups | 3k9 to +3V3 | ch1–7: 3k9 to each slot's switched 3.3 V, so they vanish with slot power. Main bus (R42/R43) and ch0 (R58/R59): 3k9 to +3V3. |
| Slot rail bleeder | none | 10 k from each switched 3.3 V slot rail (R128–R134). It sets a minimum slot **power-off time**: about 3.5 × 10 kΩ × C_rail to reach 0.1 V, e.g. 0.7 s for 20 µF. |
| +12V slot rail | 12.05 V | **13.5 V** (R88 = 20k; 13.19–13.87 V). The net is still named +12V. |
| Input protection | none | SMAJ40CA (D2) from G to G0, after the fuse. D1 is an SS5200C (200 V, 5 A). |
| Bulk caps | 4× 220 µF / 100 V | 4× 680 µF / 63 V (C21, C22, C42, C43) |
| Watchdog supply | AP7387-50 (5 V) from Vin | **MCP1792-3302** (U2, 3.3 V) from Vin. The WDI kick on AUX2 is at matching levels. |
| Watchdog power cycle | WDO → Q24 → Q23 → U9 EN. R78 = 10 k from Vin overdrives the EN clamp. | R8 = 470 k and C4 = 100 nF at U9 EN. Q23 (AO3400A) is held on by D3, C2 (1 µF) and R9 (470 k). Calculated off-time about 0.65 s. R11/R12 (1 k) discharge +5V and +3V3. |
| WS2812 D32 DIN pull-up (R75) | 10 k | 2.2 k |
| USB-C | USB_C_Receptacle_USB2.0 | JAE DX07S024WJ3R400 (J4), shield to GND, no VBUS connection |

**Watchdog use on rev C:** it is off after every MCU reset or power-up. Arm it by driving P20 low after boot, then toggle
AUX2 at least every 0.5 s (STWD100 timeout 1.12–2.24 s).

**On-board slot connector pins that go nowhere on Colibri 8:** the I/O slots' UART (59/61), SWD (22/32) and TP1–TP5, and
the comm slot's USB, SWD, USART2, BOOT0 and SLOT_AVAIL pins.

## 4. Colibri Comm Ethernet rev A and rev B

Rev B (released 2026-12-08, not built yet) has the same signals. It adds a net tie (NT1) that joins the analog ground
to the slot ground.

| Item | Detail |
|------|--------|
| Controller | WIZnet W5500, 25 MHz crystal, Pulse JXD6-0001NL MagJack |
| SPI | SCLK/MOSI/MISO on comm slot pins 8/12/14 |
| ~SCS | `OR(~SPICS0, ~SPICS1, ~SPICS2)` through 74LVC1G332. ~SPICS0 is TCA6424A P20 on a rev B carrier and MCU AUX1 on rev C. |
| ~INT | comm slot pin 48, which is MCU AUX3 |
| ~RST | comm slot pin 36, which is TCA6424A P10 |
| EEPROM | M24M01-R on the slot I2C (ch0) @0x50/0x51. Holds the module identity in the standard Colibri EEPROM layout, and is a good place for the MAC address. |
| Unused slot pins | CTRL (47), USART1, USB, SWD, BOOT0 |
| Power | POWER_3V3 from the carrier: switched by TCA6424A P00 on rev B, always on on rev C |

## 5. Colibri EEPROM layout

From the wiki page Colibri_EEPROM_Layout. The canonical source is `colibri-io-eeprom.h` in colibri-sdk. This is the
layout of I/O and comm modules; a carrier board differs in the upper 64 KB (§5.1).

| Offset | Content |
|--------|---------|
| 0x0000 | fingerprint `0xDEADFACE`, a little-endian u32 (bytes `CE FA AD DE`). |
| 0x0004 | serial |
| 0x0010 / 0x0014 / 0x0018 | vendor ID / model ID / revision |
| 0x0020–0x003C | name and link pointers and lengths |
| 0x0040 | PIC code length |
| 0x0044 / 0x0048 | module descriptor: pointer and length, 0 = none (`module-descriptor.md` in colibri-sdk) |
| 0x0080 | calibration (128 B) |
| 0x0100 | test reports (256 B) |
| 0x0200 | text area (3.5 kB): the strings and the module descriptor |
| 0x1000 | vendor area (12 kB) |
| 0x4000 | ARM PIC driver (8 kB) |
| 0x6000 | reserved (8 kB) |
| 0x8000 | vendor area (32 kB) |
| 0x10000 | co-MCU vendor area (64 kB) |

### 5.1 Carrier boards

The carrier's own EEPROM (Colibri 8 rev C: U4, 0x52/0x53 on the MCU's main I2C bus, §3a) has the layout above, except
for the upper 64 KB (decided 2026-12-26):

| Offset | Content |
|--------|---------|
| 0x10000–0x1FFFF | **reserved for carrier-specific features** (64 kB). Vendors must not use it on a carrier board. |

What is in it depends on the carrier: a feature may be missing on some, for example retained values on a future
battery-powered device. Firmware must not assume that a carrier has a given feature. In use on the Colibri 8 from rev C:

| Offset | Feature |
|--------|---------|
| 0x10000–0x17FFF | free, reserved |
| 0x18000–0x1FFFF | Hakkas' retained values (32 kB; hakkas `specifications/05-app-lifecycle-persistence.md` §2.4) |

A rev B carrier has no EEPROM: `eeprom0` (ch0, 0x50/0x51) is the comm module's there, whose upper 64 KB is vendor area.

### 5.2 Vendor and model IDs

Vendor/model IDs: CurrentMakers = 1. Colibri 3a = 1024, Colibri 8 = 1025, Colibri 8e = 1026.

I/O module model IDs (vendor 1). The list is on the wiki's
[Colibri EEPROM Layout](https://stm32world.com/wiki/Colibri_EEPROM_Layout) page, which is the registry: add a new
module there first. Pt100 and Relay were added on 2026-12-18:

| ID | Module | ID | Module | ID | Module |
|---:|---|---:|---|---:|---|
| 0 | Experiment | 6 | DIU | 12 | RS485U |
| 1 | AIV | 7 | DP1 | 13 | SSR |
| 2 | AIC | 8 | FET | 14 | TRIAC1 |
| 3 | AQV | 9 | PID1 | 15 | Pt100 |
| 4 | DII | 10 | Pt1000 | 16 | Relay |
| 5 | DIO1 | 11 | RS485I | | |

Modules with an STM32C071 co-processor (DII, DIU, PID1, RS485U) answer on the slot I2C at 0x28
(`colibri-drivers/include/coprocessor/coprocessor.h`).
