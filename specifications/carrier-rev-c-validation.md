# Colibri 8: what to validate on rev B before spinning rev C

Status date: 2026-11-29. Circuit references are to `colibri_8` @ `78a1a61` (rev B). See
[hardware-reference.md](hardware-reference.md) §3 and [findings-and-decisions.md](findings-and-decisions.md).

The aim is for rev C to contain **no untested circuit**. Everything new in rev B gets characterised, and every
planned rev C fix gets prototyped on a bodged rev B first.

## 0. Setup

### Hardware
- **Two rev B carriers**: one stays stock as the reference, and one is the "golden bodge" board that collects all
  rework (§1).
- MCU3 for the early tests, because it already runs Zephyr. MCU2, MCU6 and MCU7 as they come up.
- Ethernet module rev A, and at least 3 populated I/O modules with programmed EEPROMs (AIV, DIO1, SSR …). The
  remaining slots stay empty or get dummy loads.
- Instruments: a 4-channel scope (≥100 MHz, with a 1 GHz-class probe for the SPI edges), a bench PSU up to 50 V, a
  variable AC source or transformer (7–36 VAC), an electronic load, a current probe, an IR camera, and a reference
  thermometer/hygrometer.

### Firmware: a "bench" image built only from upstream shells
Most tests don't need application code. Build one image, for example `samples/carrier_bench/`, with the Zephyr shells
turned on:

```
CONFIG_SHELL=y
CONFIG_I2C_SHELL=y          # raw transfers on the root bus and each mux channel
CONFIG_GPIO_SHELL=y         # TCA6424A pins, AUX1–4, SPICS1/2, slot-count straps
CONFIG_FLASH_SHELL=y        # carrier and MCU flash: read, write, erase, verify
CONFIG_EEPROM_SHELL=y       # slot, comm and bodged carrier EEPROMs
CONFIG_SENSOR_SHELL=y       # HDC2010
CONFIG_NET_SHELL=y          # W5500: ping, iface, stats (Ethernet tests only)
CONFIG_SPI_SHELL=y          # if available in v4.4, for raw W5500 register reads
```

Add a few custom shell commands where upstream has none: an LED-strip pattern, a "power all slots on/off at once"
command, and a "flash pattern fill + CRC" soak command. Build it for `colibri_mcu3` on the current shield, adapted
for rev B (TCA index 0 = comm, 9 LEDs). Carrier validation then doesn't wait for the MCU2 port.

### Quick check before anything else
- **V0. Does the carrier flash respond on rev B with today's firmware?** It shouldn't. Rev B selects the flash only
  when CS_EN0, ~SPICS1 and ~SPICS2 are all low, but the current overlay idles the SPICS lines high (the `slot_spi_sel`
  gpio-leds are "off"). Read the JEDEC ID with the SPICS lines idle, then again with them driven low. Expected:
  nothing, then `EF 40 18`. This confirms the decode is understood before any bodging.

## 1. Prototype the rev C fixes (bodge on the golden board)

| ID | Rev C change | Bodge on rev B | Validate | Pass |
|----|--------------|----------------|----------|------|
| **P1** | **Restore the carrier EEPROM**, at an address that doesn't clash with the comm module | M24M01 on a SOIC-8 breakout, dead-bugged to SDA0/SCL0 at the R58/R59 pads with 3V3 and GND. Strap **E2 = 1, E1 = 0** to get **0x54/0x55**. WC to GND. | Scan ch0 with the comm module fitted: devices at 0x22, 0x40, 0x50, 0x51, 0x54 and 0x55. Write and read back the full 128 KiB on both EEPROMs. Program the carrier image (`colibri-drivers` "Colibri 8" 1025) and boot the runtime with slot 0 at 0x54 and the comm module at 0x50 as its own slot. | No address conflicts. Both images enumerate correctly. The carrier driver loads as slot 0. |
| **P2** | **Separate the carrier flash and comm chip selects (F1).** Recommended logic: the carrier flash decodes **sub-address 11** (CS_EN0 low with ~SPICS1 and ~SPICS2 both *high*, which is their idle state), and the comm slot keeps **sub-address 00**. Every existing comm module, including Ethernet rev A, keeps working unchanged, and so does today's firmware assumption that the flash is CS_EN0 with SPICS idle. | Lift U3 pins 1 and 3. Feed ~SPICS1 and ~SPICS2 to them through a dead-bugged 74LVC2G04 (dual inverter). | (a) Carrier flash works with the SPICS lines idle. (b) The W5500 works with SPICS = 00. (c) **Crosstalk soak**: fill the carrier flash with a CRC'd pattern, run W5500 traffic (zperf, plus a ping flood) for ≥12 h, interleave LittleFS writes, then verify the CRC and check the W5500 error counters. | The CRC is intact, there are no W5500 register corruptions and no MISO contention on the scope. Firmware rule confirmed: set the sub-address *before* asserting CS_EN0. |
| P2-alt | Quick unblock for Ethernet software work only | On a second board, lift U5 pin 1 (carrier flash /CS) and tie it to 3V3 through 10 k. | The W5500 works on the stock decode (SPICS = 00 + CS_EN0). | DHCP, ping and zperf work. This unblocks T4.x while P2 is designed. |
| **P3** | **Watchdog interface levels** (see C4 for the measurement that decides it) | If C4 shows the 3.3 V kick is unreliable: put a 2N7002 + pull-up to the STWD100 VCC on WD_KICK (a level shifter, and the polarity doesn't matter for a toggling kick). Alternatively, power U10 and R84/R93/R94 from 3V3 and confirm the power-cycle path still works. | Enable the watchdog, kick it at 100 ms for 1 h, then stop kicking. | No trip while kicking. A full power cycle follows within the timeout once kicking stops. |
| P4 | Carrier flash /HOLD and /WP pull-ups (F8) | Optional 10 k from U5 pins 3 and 7 to 3V3 | Software check is enough: read SR2 (command 0x35) and confirm QE = 1 on every board | QE = 1. Add the pull-ups in rev C anyway. They cost nothing. |
| P5 | Slot power **default-off** (see C2) | Swap R62–R74 and R97 (PWR_Xn pull-ups to 3V3) for pull-downs on the golden board | Power up with MCU held in reset: no slot or comm power. Firmware enables slots one at a time. | No slot is powered before firmware asks. Runtime still enumerates all slots. |
| P6 | WS2812 data edge (see C6) | Change R75 (10 k pull-up on D32 DIN) to 1 k–2.2 k | Scope D32 DIN | Rise time well inside the WS2812 T0H window. No flicker. |

## 2. Characterise what rev B introduced or changed

| ID | What | How | Pass / decides |
|----|------|-----|----------------|
| **C1** | **Input supply with the smaller bulk caps.** Rev A had 2× 1000 µF, rev B has 4× 220 µF. The input is a **single diode (D1), by design**: see the input-power constraint in §4. The simulation in §4 predicts about 10 Vpp of ripple at 24 VAC and 15 W. | Worst-case load: MCU6 at 550 MHz, 7 slots and comm powered, all 9 LEDs white, +12 V loaded. Measure the actual input power first, because the §4 sizing assumes 15 W. Scope Vin (trough and ripple), the capacitor ripple current and the 5 V and 3.3 V rails at **9, 18, 21.6, 24 and 26.4 VAC**, at both 50 and 60 Hz if possible. Also do a brown-out ramp and a hot-plug input surge. Measure the open-circuit voltage of a typical HVAC 24 VAC transformer. | The Vin trough stays ≥ 7 V and the rails stay in regulation. This confirms the rev C capacitance and voltage rating in §4 and the power available at low line. |
| **C2** | **Slot and comm power default to ON.** The PWR_Xn lines are pulled up to 3V3 (R62–R74, R97) while the TCA6424A pins are still inputs, so every slot and the comm module power up at once, before firmware runs and for as long as ~IO_RESET is low. | With 7 modules and the comm module fitted: scope 3V3 at the MCU, the slot 3V3 and 5 V, and the inrush current on a cold power-up. Also test with the MCU held in reset, and with switching all 8 at once from firmware. | No MCU brown-out or reset and no I2C upset. **Decides P5** (default-off in rev C, recommended). |
| C3 | Comm slot power switch (Q27 → Q25) | Voltage drop and rise time at 150 mA (W5500 active); switching while the W5500 is running | Drop < 100 mV. A clean re-init after a power toggle. |
| **C4** | **Watchdog.** U10 runs from the **5 V LDO** (AP7387-50), and ~WD_ENABLE (R84) and the Q24/Q23 gates are pulled up to 5 V. (a) Can a 3.3 V MCU output drive WDI high reliably? The datasheet value wasn't available when this was written, but CMOS inputs are often 0.7·VCC = 3.5 V. (b) AUX1 sees 5 V through 10 k: check that the pin is 5 V tolerant on each MCU (PB8 on the STM32s, GPIO22 on the RP2350), including when the MCU is unpowered. (c) The new Q24/Q23 power-cycle path. | Read the STWD100 datasheet thresholds. Scope WDI/WDO/EN and 3V3. Enable the watchdog and kick it for 1 h. Stop kicking and capture a full power cycle, measuring the off-time and checking that the board comes back up and stays up (no boot loop). Press SW2. Measure ~WD_ENABLE while 3V3 is off during the cycle. | No false trips while kicking. One clean power cycle when kicking stops. No pin overstress. **Decides P3.** |
| C5 | Comm slot signals | Toggle RST_X0 (TCA P10) and COMM_CTRL (AUX4) and check them at X8. Check the W5500 ~INT reaches AUX3 (PB12). For USART1 TX/RX crossover, use a loopback on an extender or bare comm-slot test card. | All signals land on the right X8 pins with the right polarity. |
| C6 | 9-LED WS2812 chain (D32 new, first in the chain) | Scope D32 DIN after the inverting Q22 with its 10 k pull-up to 5 V (R75). With about 20 pF, the 10 k pull-up gives roughly 200–400 ns rise times against a 400 ns T0H. Run patterns at full brightness during SPI and I2C load. | Clean edges, no flicker, and the chain order is D32, then D16…D23. **Decides P6.** |
| C7 | Power from the debug probe (J2: JP1 = 3.3 V, new D29 + JP2 = 5 V) | Boot the MCU and carrier from the probe alone with slots off, then connect Vin with the probe still attached | Boots from the probe. No back-feed into the probe. Note the probe current limit in the docs. |
| C8 | Per-slot power and reset (gate driver now AO3400A) | Every slot: 3.3 V and 5 V on and off, reset assert and release, EEPROM readable only when powered | All 7 slots behave identically. |
| C9 | HDC2010 accuracy and placement | Compare against the reference instrument after 1 h at full load | Within the datasheet limits once self-heating near the regulators is accounted for. If not, move the sensor in rev C. |
| **C11** | **Chip-select default state.** Rev B has no pull-ups on CS_EN0–7 (TCA6424A P20–P27) or ~SPICS1/~SPICS2, and the MCU modules have none on PA4/PA8 either. With the TCA6424A pins still inputs, the carrier flash (`OR(CS_EN0, ~SPICS1, ~SPICS2)`) and every slot ~SS float, so the carrier flash can be selected from power-up until firmware drives the lines. It then shares MISO with the on-module flash. | Scope CS_EN0, ~SPICS1/2 and U5 /CS from power-up through firmware init, with and without the PA4/PA8 hog. Repeat with modules fitted (slot-side pulls). | U5 /CS stays high from the moment GPIO is initialised. Rev C: 10 k pull-ups on CS_EN0–7, which make the default safe for both the stock decode and the P2 decode. |
| C10 | Slot-count straps | Read SLOT_AVAIL[4:0] on every MCU. Expect **7** (R1–R3 pull up, R4–R5 pull down), and on MCU7 make sure the internal pulls are disabled. | 7 on all MCUs. |

## 3. Bus margins and system tests (all rev B circuitry carries into rev C)

| ID | What | How | Pass / decides |
|----|------|-----|----------------|
| **S1** | **Shared SPI bus signal integrity.** The bus is about 250 mm long with up to 10 loads (MCU flash, carrier flash, 7 slots, comm). | Scope SCLK and MISO at the far end (X7, X8) with modules fitted. Sweep `spi-max-frequency` through 4, 8, 16, 20 and 25 MHz, running a flash read-verify loop and a W5500 register read-back loop. | Report the highest error-free clock with margin. **Decides rev C series termination and the routing.** It also sets the board defaults in the DTS. |
| **S2** | **I2C margins at 400 kHz** (the uncommitted change moved to fast mode) | Measure rise times on the root bus and on each mux channel with modules fitted. The pull-ups are 3k9 on the carrier, in parallel with each module's own pull-ups. | tr ≤ 300 ns and VOL within spec. **Decides the rev C pull-up values.** If 400 kHz fails, keep 100 kHz. |
| S3 | 3.3 V budget | Measure the 3V3 rail (TPS563201) at worst case: MCU6 at 550 MHz, all slots, comm module, USB | ≥30 % headroom. |
| S4 | Thermal | 1 h at worst case, IR camera on U9, U8, U11, U2 (the LDO dropping 36–50 V down to 5 V) and Q25 | All parts within their ratings at maximum ambient. **Check U2 dissipation at 50 V input.** |
| S5 | Each MCU module in the carrier | Run the bench image on MCU2, MCU6 and MCU7 as each port comes up. On MCU7, check BOOT0/SW3 (inverted to BOOTSEL). | Same results as MCU3. |
| S6 | Full system soak | The runtime with all slots, Ethernet and LEDs for ≥72 h, with periodic slot power cycles and comm resets | No lockups. The external watchdog stays enabled with no trips. Flash and EEPROM CRCs are intact. |

## 4. Rev C change list

Status as of 2026-11-30, from the `colibri_8` working-tree schematic (not committed, not fabricated). Every "In schematic"
item was checked in the exported netlist.

| # | Change | Status | Implementation in the schematic |
|---|--------|--------|---------------------------------|
| 1 | Restore the carrier EEPROM | **In schematic** | M24M01 U4 on the **root I2C bus** (upstream of the TCA9548A), E1 = 1, E2 = 0, so **0x52/0x53**. WC is open (internal pull-down, writable). |
| 2 | Separate the carrier flash and comm chip selects (F1) | **In schematic** | CS0 is now **AUX1 → `~SLOT_CS`** (native GPIO, R111 10 k pull-up), feeding U3 and the comm slot ~SPICS0. A 74LVC1G04 (U12) inverts ~SPICS2 into U3. Carrier flash = SLOT_CS low, SPICS1 low, **SPICS2 high**. W5500 = all three low. They can't both be selected. P2 soak still recommended once boards exist. |
| 3 | Watchdog levels | **In schematic** | U10 STWD100 and R84/R93/R94 run from a 3.3 V LDO on Vin: **MCP1792-3302H/DB** (55 V, SOT-223). ~WD_ENABLE moved from AUX1 to **TCA6424A P20** (R84 pull-up, disabled by default). The kick stays on AUX2. |
| 4 | Slot and comm power default-off | **In schematic** | PWR_X1–7: pull-downs (R62–R74). PWR_X0 (comm): R112 pull-down → Q26 (AO3400A) → Q25 (AO3401A) P-FET. **All active-high, all off by default.** RST_X1–7 pull-downs (R97–R103), so slots are held in reset. RST_X0 has no pull. |
| 5 | Input 9–24 VAC, 63 V bulk caps, single diode | **In schematic and layout** | 2× **910 µF / 63 V** (C21, C22; EMHS630ARA911MMN0S, 19×22 mm). The 910 µF cans are 1 mm larger than the 18×22 footprint, so fitting four would have meant too many layout changes, and the parts are not cheap. D1 remains the single series diode. See §4.1. |
| 6 | Stronger WS2812 data pull-up | **In schematic** (not scoped) | R75 = 2.2 k. C6 is still open until the scope arrives. |
| 7 | Carrier flash /HOLD and /WP | **In schematic** | Tied directly to +3V3. Safe with QE = 1 on a 4-wire bus with no quad commands. |
| 8 | SPI series termination and I2C pull-up values | Open | Without a scope: suggest 0402 0 Ω footprints on SCLK/MOSI/MISO near X0 and a DNP footprint next to each I2C pull-up. |
| 9 | USB-C receptacle | **In schematic** | J4 JAE DX07S024WJ3R400 (24-pin, USB 2.0 only used), shield S1–S4 to GND, CC1/CC2 5.1 k, VBUS not connected (no VBUS sensing). Footprint still to be checked against the JAE drawing. |
| 10 | Sensor placement and LDO thermal fixes | Open | C9, S4. A thermocouple or IR check is enough for a first look. |
| 11 | Pull-ups on all chip selects (C11, F9) | **In schematic** | CS_EN1–7: R104–R110 to 3V3. CS0: R111 on `~SLOT_CS`. U5 /CS: R95. |

**Firmware impact of rev C** (the `colibri_8` shield needs a rev C variant):
TCA6424A P20 = ~WD_ENABLE (not CS_EN0) · CS0 = AUX1 (native GPIO, so the F2 cost is gone for flash and Ethernet) ·
carrier flash access = AUX1 low with ~SPICS1 low and **~SPICS2 high** · carrier EEPROM on i2c1 @0x52 (no mux channel) ·
slot and comm power active-high and default-off, so firmware must power up each slot before reading its EEPROM.

### 4.1 Input power: constraint and bulk capacitor sizing

**Constraint: never use a bridge rectifier.** In HVAC installations, one side of the 24 VAC transformer secondary
(**G0**, the common) is grounded externally. On Colibri, G0 is board GND (J3.1, through R7 = 0 Ω) and it is also
passed to every slot. A bridge rectifier puts its negative-going diode straight across the grounded AC line, so
on every other half-cycle it shorts the transformer through the earth bond. The result is magic smoke. This is a
well-known HVAC trap. The single series diode (D1) is therefore deliberate, and the input is **half-wave**: the bulk
caps must carry the load for almost a full mains period (20 ms at 50 Hz).

**Sizing method.** Time-domain simulation (`halfwave.py`, see below): AC source with 0.5 Ω source impedance → 0.6 V
diode → C → **constant-power load**, because the switching regulators draw more current as Vin falls. Floor:
**Vin ≥ 7 V** (TPS54560 → +5 V plus dropout, and the AP7387-50 watchdog LDO). Load: **15 W**, which is what
"0.5 A at 24 VAC" works out to with the rev B average Vin. Line tolerance ±10 %. 50 Hz is the worst case.

Capacitance needed to deliver the full 15 W at the low-line point:

| Input (nominal → −10 %) | C needed @ 50 Hz | @ 60 Hz | Cap ripple current (rms) | Diode peak |
|-------------------------|-----------------:|--------:|-------------------------:|-----------:|
| 24 VAC → 21.6 VAC | 560 µF | 470 µF | 1.7 A | 6 A |
| 20 VAC → 18 VAC | 860 µF | 720 µF | 2.0 A | 7 A |
| 18 VAC → 16.2 VAC | 1 120 µF | 930 µF | 2.2 A | 7 A |
| 12 VAC → 10.8 VAC | 5 300 µF | 4 400 µF | 3.0 A | 9 A |
| 9 VAC → 8.1 VAC | **not possible** at any capacitance | | | |

Maximum constant power that keeps Vin ≥ 7 V at low line (50 Hz):

| Bulk C | 8.1 VAC (9 −10 %) | 9.0 VAC | 10.8 VAC (12 −10 %) | 13.5 VAC (15 −10 %) |
|-------:|------:|------:|------:|------:|
| 880 µF (rev B) | 1.7 W | 2.5 W | 4.3 W | 7.7 W |
| 1 500 µF | 2.7 W | 3.9 W | 6.9 W | 12.5 W |
| 2 200 µF | 3.6 W | 5.2 W | 9.2 W | 16.8 W |
| 3 300 µF | 4.6 W | 6.8 W | 12.0 W | 21.8 W |

**Voltage rating.** This is set by the *maximum* input, not the minimum:

- 24 VAC +10 % = 26.4 VAC, which gives a 36.7 V peak after the diode.
- Class 2 HVAC transformers often read **28–30 VAC at light load**. 30 VAC gives a 41.8 V peak.
- Contactor and relay coils on the same 24 VAC line add switching transients.
- **35 V caps are not acceptable.** **50 V is the bare minimum**, and it only holds if the light-load voltage stays ≤ 30 VAC
  and the DC input is limited to about 36 V.
- **63 V is recommended.** It has margin for transformer regulation and transients, room for a TVS clamp below the
  capacitor surge rating, and it allows a DC input up to about 48 V. It still costs much less than the 100 V parts rev A and rev B use.

**Ripple current.** This is the hidden cost driver. At full power the bulk bank sees about 1.7 A rms at 21.6 VAC.
Ripple current is rated at 100/120 Hz, and half-wave ripple is at 50/60 Hz, so derate to about 0.8×. Use low-ESR
105 °C parts and split the current across ≥ 2 caps. Size for the *combined* ripple rating at least as carefully as
for the capacitance.

**Recommendation for rev C**

- Spec **9–24 VAC** (50/60 Hz) with **full power (15 W) from 18 VAC**. Below 18 VAC, document a derating curve.
  At 9 VAC only about 3–4 W is available, which covers the MCU, the comm module and a few low-power slots.
- Spec **9–48 VDC**. DC has no ripple issue, so the minimum DC input stays at about 7 V.
- Bulk bank: **1 000–1 500 µF / 63 V**, low-ESR, 105 °C, ≥ 2 parts, total ripple rating ≥ 2 A at 100 Hz.
  This covers −20 % tolerance plus ageing at the 18 VAC full-power point.
- Firmware hook: measure Vin, or detect the 5 V buck dropping out, and refuse to power slots beyond a budget at low line.
  This needs a Vin sense divider to an MCU ADC pin, which the connector doesn't have today, so consider it for rev C.

**Candidate: Nichicon 820 µF / 63 V** (simulated 2026-11-29: 15 W, 50 Hz, Vin floor 7 V; "−20 %" = lower capacitance tolerance)

| Bank | Full 15 W down to (nominal VAC, at −10 % line) | At 24 VAC −10 %: trough / ripple | Max power at 9 VAC | Max power at 12 VAC −10 % |
|------|-----------------------------------------------|----------------------------------|--------------------|---------------------------|
| 1× 820 µF | 20.4 VAC (22.4 VAC with −20 % C) | 16.3 V / 13 Vpp (11.9 V / 18 Vpp) | 2.3 W (1.9 W) | 4.0 W (3.2 W) |
| 2× 820 µF | 15.7 VAC (17.0 VAC with −20 % C) | 22.7 V / 6 Vpp (21.3 V / 8 Vpp) | 4.2 W (3.5 W) | 7.4 W (6.1 W) |
| 4× 820 µF (earlier direction, dropped) | 13.0 VAC (13.7 VAC with −20 % C) | 25.0 V / 2.9 Vpp (24.5 V / 3.7 Vpp) | 6.7 W (5.9 W) | 11.9 W (10.4 W) |

The total capacitor ripple current depends on the load, not on the capacitance: 1.5–1.8 A rms at full power between
18 and 21.6 VAC. A single capacitor carries all of it, and at 50 Hz it needs a ratings-table check (the 50 Hz
multiplier is about 0.7–0.8 of the 120 Hz rating). With 2× 820 µF each part carries about 0.8–0.9 A rms.

**Decision input:** 2× 820 µF / 63 V meets the "full power from 18 VAC" target even at −20 % tolerance.
1× 820 µF only supports 24 VAC ±10 % at full power, and puts the whole ripple current on one part.

**Decision (rev C layout, 2026-11-30): 2× 910 µF / 63 V** (C21, C22, EMHS630ARA911MMN0S, 19×22 mm). The 4-can bank
was dropped: the 910 µF cans are 1 mm larger than the 18×22 footprint, fitting four would have meant too many layout
changes, and the parts are not cheap. Simulated
(15 W, 50 Hz, Vin floor 7 V; the −20 % figures are in brackets):

| Bank | Full 15 W down to (nominal VAC, at −10 % line) | At 24 VAC −10 %: trough / ripple | Max power at 9 VAC | Max power at 12 VAC −10 % |
|------|-----------------------------------------------|----------------------------------|--------------------|---------------------------|
| **2× 910 µF** | **15.2 VAC (16.3 VAC)** | **23.2 V / 5.4 Vpp (22.0 V / 6.8 Vpp)** | **3.1 W (2.6 W)** | **8.0 W (6.7 W)** |

This still meets the "full power from 18 VAC" target with margin. Ripple current is about 0.76 A rms per part at
21.6 VAC and up to about 0.9 A rms at 18 VAC. **Check the EMHS ripple rating at 50 Hz**, using the frequency
multiplier from the datasheet. Publish the derating: about 3 W at 9 VAC and about 8 W at 12 VAC (−10 %). New item
for C1: measure the **inrush** current into 1.8 mF on hot-plug at 26.4 VAC, and check D1 (B560C) surge rating and F1
against repeated plug-ins.

The simulator is kept at `specifications/tools/halfwave.py` (run `python3 halfwave.py <watts> <vin_floor>`).

## Results log

### 2026-11-29: golden board, MCU6 rev A, no modules fitted

Bench image: the upstream shell sample over USB CDC-ACM (device_next), plus I2C, GPIO, flash, SPI and device shells.

| Item | Result |
|------|--------|
| V0 (I2C tree) | Root bus: only the TCA9548A @0x70. Ch0: TCA6424A @0x22 and HDC2010 @0x40 (ID 0x5449 / 0x07D0). No 0x50, which is correct with no comm module. |
| C2 (power default) | TCA6424A at power-up: config FF FF FF (all inputs). Input P0 = **0xFF**, so the comm slot and all 7 slots are powered before firmware runs. P1 (resets) = 0x00 floating, P2 (CS_EN) = 0x00 floating. |
| C10 | SLOT_AVAIL = **7** on MCU6. The H7 resets pins to analog, so configure them as inputs before reading. |
| C11 | PA4/PA8 read 0 and CS_EN0 reads 0 (floating) before firmware. Mitigated in firmware: `colibri_mcu6` hogs PA4/PA8 high at GPIO init. With the hog active and nothing selected, a raw JEDEC read returns 00 00 00. Not scoped yet. |
| Carrier flash U5 | Selected alone (P20 low, ~SPICS1/2 low, PB2 high): JEDEC **EF 40 18**, SR1 0x00, SR2 **0x02 (QE = 1, P4 passes)**, SR3 0x60, blank at 0x000000 and 0xFFF000. |

Shell gotchas: `gpio set` is logical, so on the active-low SPICS hogs `1` means *asserted*, which is low. `gpio conf` rewrites
a pin's flags and can invert a driver's CS sense, so never `conf` PB2. A W25Q command needs a rising CS edge to end it,
so strobe ~SPICS1 around each raw `spi transceive`.

## 5. Order of work

1. **V0** plus the bench firmware on MCU3 (rev B overlay variant).
2. The non-invasive measurements on the stock board: **C1, C2, C4, C6, S1, S2**. These give the biggest rev C answers for the least effort.
3. **P2-alt** on a second board, so Ethernet software (T4.x) is unblocked immediately.
4. The golden-board bodges **P1, P2, P3, P5, P6**, each re-tested on its own.
5. Repeat C8, C10 and S5 per MCU as the MCU2, MCU6 and MCU7 ports land.
6. The **S6 soak** on the golden board with the runtime. Its pass is the gate for releasing rev C.

Record results per board serial in `specifications/validation-results/<board>-<date>.md`, with scope captures
alongside.
