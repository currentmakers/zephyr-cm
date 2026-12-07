# Colibri hardware review, 2026-12-04

Current KiCad revision of each product (working tree), netlist exported with kicad-cli, ERC run.
Findings are reported only; no KiCad file was changed.

## Colibri AIV rev C — ERC clean
- Input: 30k/10k 0.1 % divider (exactly ÷4) → 10 µF → LM358 follower (+12 V) → 100 Ω → ADS1115, Schottky clamp to +3V3.
- (Medium) The clamp current is limited only by the 100 Ω (R5/R6). An input above about 14 V (e.g. 24 V wired to an
  input by mistake) drives the LM358 output above 3.6 V, and the op-amp then pushes up to its short-circuit current
  (tens of mA) through the Schottky into the slot's +3.3 V rail. Suggest 1-4.7 kΩ for R5/R6 (the ADS1115 input is
  high impedance; at 128 SPS the RC is no problem), or supply the LM358 from +5 V.
- (Info) Input impedance 40 kΩ; many 0-10 V sources expect ≥ 10 kΩ, fine, but not "high impedance" as the site said.
- (Info) LM358 output does not reach 0 V exactly under load; the bench reads 6-8 mV at 0 V. Calibration offset covers it.
- (Open) On the bench, X6 AQ1 → X3 AI1 read 0.79 × the AQV meter value with the nominal k (÷4, 0.0005 V/count),
  though neither design has a series resistance that explains it. Measure X3 terminal b with a meter while connected;
  if it reads the AQV value, check R1/R3 as assembled on the bench AIV.

## Colibri AQV rev C — ERC clean
- MCP4725 (VDD = +3V3 as reference) → ÷2 → 1 µF → LM358 non-inverting ×7.8 (+12 V) → terminal directly. Overall 3.9,
  3.14 mV per count, nominal k = 318 counts/V.
- (High, behaviour) At power-up each MCP4725 loads its EEPROM value, mid-scale from the factory: the outputs sit at
  about 6.5 V until the firmware writes them (seen on the bench). Fix at manufacturing: write 0 to the DAC EEPROM
  (MCP4725 "write DAC and EEPROM" command), and/or have the driver write 0 V in its init.
- (Medium) The DAC reference is the carrier's +3.3 V rail (TPS563201, a few % tolerance), so a module calibrated on
  one carrier is off by the rail difference on another. A DAC with an internal reference (e.g. MCP47FEB22 with 2.048 V
  internal ref, or DAC80501) would make the calibration portable.
- (Low) The LM358 drives the terminal and the cable directly, with no series resistor inside the loop; long cables
  (capacitance) can make it ring. A 47-100 Ω series resistor with feedback taken after it would help.
- (BOM) MPN/MF missing for C1-C6, R1-R8, U1-U3 (LCSC numbers present).

## Colibri FET — rev B as released (fabricated, on the bench) and the rev B redesign in the working tree
Released rev B (HEAD): PCA9536 @0x41, IRLL110 outputs, 2N7002 LED drivers, BAV116 D5-D8 from each terminal to G.
- (High, safety) D5-D8 return to G, the raw carrier supply. On an AC-powered carrier the negative half-cycle flows
  G0 → MOSFET body diode → terminal → D5-D8 → G: a short through a BAV116 (≈0.25 A) of the transformer. Rev B is
  DC-only; the wiki and site now say so. (The redesign removes D5-D8 and adds SMAJ58A TVS diodes.)
- (Medium) 3.3 V gate drive; IRLL110 RDS(on) only specified from 4 V (as discussed earlier).
- (Medium) Each terminal uses one M.2 contact (a/b on pins 65/67, c/d on 41/43), while the carrier joins three
  contacts per terminal (35/47/65 etc.). Up to 1 A per output through one contact exceeds a typical 0.5 A M.2
  contact rating; connect all three contacts per terminal (also on the redesign). G0 return: 4 of the 5 G0 contacts
  (15 unused) for up to 4 A total.
- Driver mapping verified: IO0 → Q5 → a, IO1 → b, IO2 → c, IO3 → d; LED D1-D4 follow.

Redesign in the working tree (uncommitted, not fabricated): TCA6408A + DMN10H220L + AO3400A LED drivers + SMAJ58A.
- (High) U1 TCA6408A pin 16 VCCP is not connected (ERC errors pin_not_connected / power_pin_not_driven): the port
  side has no supply, so no output can switch. Connect VCCP to the slot's +5V (only J1.44 is on +5V now) for 5 V gate
  drive; VCCI stays on +3V3.
- (Info) TCA6408A ADDR = GND → I2C address 0x20; the io_fet driver (PCA9536 @0x41, its registers) must be changed.
- (Info) ERC also reports power-output pins tied together on J1 (3.3V and G0 pins): a symbol pin-type issue in the
  connector symbol, harmless; the other Colibri modules show the same if ERC checks power outputs.
- (BOM) MPN missing for U1 (TCA6408APW).

## Colibri MCU6 rev A — ERC: only the connector symbol's tied power-output pins
- Core supply: SMPS direct (VLXSMPS → 2.2 µH → VCAP/VFBSMPS, 3× 2.2 µF + 10 µF): matches ST's SMPS-only scheme and the
  firmware's power setting.
- (Low) ~Flash_CS (PB2) has no pull-up. The module flash shares SPI1 with the carrier bus; while the MCU is in reset
  or before the pin is configured, CS floats. A 10 k pull-up to 3.3 V is cheap insurance (also on MCU2).
- (Check) HSE crystal X322516MLB4SI with 20 pF load capacitors: confirm against the crystal's specified CL (if it is
  a 9-12 pF part, 20 pF caps pull it low by tens of ppm; harmless for USB FS, worth matching).
- (Info) No LSE: the RTC runs from LSI (±several %), so the wall clock needs SNTP.

## Colibri AIC rev C — ERC clean
- 150 Ω 0.1 % floating shunt per input, LM358 unity difference amp (100 k 0.1 %, 10 µF → 1 s time constant), ADS1115.
- (Medium) No current limit: a supply wired straight across an input (24 V / 150 Ω = 160 mA, 3.8 W) burns the
  1206 shunt; the 26 V TVS does not clamp at 24 V. A PTC fuse (e.g. 50 mA hold) in series with each input would protect it.
- (Low) 10 µF 0603 X5R as the matched filter capacitors (C1/C5, C2/C7): their DC-bias drift and ±10-20 % tolerance
  unbalance the difference amplifier at frequency only (DC is set by the 0.1 % resistors); fine for slow signals.

## Colibri SSR rev C — ERC clean
- AQY212GSZ PhotoMOS ×2, all three contacts per terminal used (good).
- (Low) PhotoMOS LED driven directly from the PCA9536 through 470 Ω: ≈4.5 mA, above the AQY212's maximum operate
  current but below the usual 5-10 mA design point; 330 Ω would give margin at temperature.
- (Cosmetic) No gate pull-downs on the 2N7002 LED drivers: the PCA9536's internal 100 k pull-ups light both indicator
  LEDs at power-up until the driver configures the expander (the relays stay open). 100 k pull-downs fix it.
- (Check) The site states 80 mA max; the AQY212GSZ's own rating should decide the published current.

## Colibri Pt1000 rev C — ERC clean
- MAX31865 ×2, Rref 3.9 k 0.1 %, 2-wire, CS decode: U4 = OR(~CS0, ~CS1) → U2, U5 = OR(~CS0, ~CS2) → U3.
- (High) U4/U5 are SN74AHCT1G32 on +3V3. AHCT parts are specified for VCC 4.5-5.5 V only; at 3.3 V the logic levels
  and timing are not guaranteed. Use SN74LVC1G32 or SN74AHC1G32 (2-5.5 V), same footprint and pinout.
- (Info) 2-wire only: about 0.26 °C per ohm of cable resistance; 3-wire would need the FORCE2 path routed.
- (Info) No firmware driver for the module yet.

## Colibri DIO1 rev B — ERC: 4 warnings, LED symbol differs from the cmlib copy (cosmetic)
- MAX14906, VDD (field) = G, EN = slot ~RESET, all 3 contacts per terminal, 470 pF per output. DC carrier only (as documented).
- (Info) ~VDDOK pulled up to +12 V (R8 24.9 k) but not routed to the slot; supply status only via SPI.

## Colibri TRIAC1 rev C — ERC clean
- Z0103MN (1 A, sensitive gate) fed from G, LTV-3063 zero-crossing optotriac, 220 Ω LED (≈9 mA), 33 Ω gate path.
- (Medium) No RC snubber across the triacs. Sensitive-gate triacs with inductive 24 VAC loads (contactor coils, actuators)
  risk dV/dt retriggering and commutation failure; a 100 Ω + 10-47 nF snubber per output, or a snubberless triac, helps.
- (Low) 33 Ω gate resistor: 34 V peak / 33 Ω ≈ 1 A at the optotriac's surge limit; fine because zero-crossing firing
  keeps the voltage low, but leaves no margin above 26.4 VAC.
- (Info) Each terminal uses two of its three connector contacts (a: 35/65, b: 37/67, c: 53/71, d: 43/73).

## Colibri DP1 rev B — ERC: 2 warnings (SM739x symbol not in cmlib; M24M01 symbol differs) — library housekeeping only
- SM7391 + M24M01 on the slot I2C, +3V3 with 2× 100 nF. No issues. No firmware driver yet.

## Colibri PID1 rev C — ERC clean
- STM32C071 with private SPI2 (MAX31865) and I2C2 (MCP4725), slot SPI peripheral on ~CS0, slot I2C, SWD, ~RESET.
- (Low) The unused LM358 half (U6B) has both inputs on GND and its output open; a follower with the + input at a mid
  voltage is the textbook termination.
- (Info) Output stage as on the AQV: the DAC reference is +3V3 (rail-dependent calibration), and the MCP4725 powers
  up at its EEPROM value (mid-scale, ~6.5 V) until the STM32C071 writes it: the module firmware should write the DAC
  EEPROM to 0 once.
- (BOM) MPN missing for U4 (STM32C071KBT6).

## Colibri DII rev B (working tree, uncommitted; no release folder) — ERC clean
- 1 k (1218, 1 W) → EL357N LED with SM4007 reverse diode per input; collector pulled up by the indicator LED + 470 Ω
  from +5 V (so the LED shows the input state, and the pull-up is stiff enough for fast pulses). Good.
- (Medium) The 1 k series resistor dissipates (V-1.2)²/1k: 0.52 W at 24 V, 0.88 W at 30 V, 1.21 W at 36 V, above its
  1 W rating at the top of the carrier's 12-36 V range. A 2.2 k (or a constant-current input) halves it; the EL357N
  then gets ≈10 mA at 24 V, still enough.
- (BOM) MPN missing on most parts, incl. U2 (STM32C071KBT6).

## Colibri DIU rev C — ERC clean
- Pull-up 10 k to +12 V per input, ÷2 into a 2N7002 whose drain (10 k to +3V3) is the MCU input; second 2N7002 for the
  LED. The MCU never sees the field voltage; inputs tolerate ≈40 V (2N7002 VGS). Good.
- (Info) Wetting current 1.2 mA; fine for clean contacts, low for oxidising contacts in harsh environments.
- (Site) The JSON said "Isolated digital" for DIU; corrected (it has no isolation).

## Colibri RS485I rev A — ERC: 1 warning (LED symbol differs from cmlib)
- ISOW1432 with integrated isolated power, full-duplex pins tied for half duplex, DE/~RE on RTS. Fine.
- (Low) The isolated bus-side ground is not on a terminal (only a/b, one contact each), so a signal-ground wire cannot
  be connected; no termination/bias resistors on the module (document: external).
- (Site) The JSON listed an STM32G431KB; the board has an STM32C071KBT6. Corrected.

## Colibri RS485U rev B — ERC: 2 warnings (LED symbol differs from cmlib)
- 2× SP3485 (3.3 V), PSM712 on all four lines, DE/~RE on RTS, activity LEDs via AO3401A from TX/RX.
- (Low) No termination/bias on the module (document: external). Non-isolated (bus referenced to GND).
- (Site) The JSON listed an STM32G431KB; corrected to STM32C071KBT6.
- (BOM) MPN missing for U3 (STM32C071KBT6).

## Colibri MCU2 rev C — ERC clean
- Internal LDO (2× 2.2 µF VCAP), HSE 16 MHz, LSE 32.768 kHz (Q13FC135, 20 pF caps OK for its 12.5 pF CL), BOOT0 and
  ~IO_RESET pull-downs (the carrier mux/expander stay in reset until the firmware drives ~IO_RESET high: intended).
- (Low) As MCU6: no pull-up on ~Flash_CS (PB2) on the shared SPI bus; ~WP has a pull-down (harmless while the flash's
  status-register protection is off, the factory state). HSE crystal load capacitance: check as on MCU6.

## Colibri MCU7 rev B (working tree) / rev A (released) — ERC clean
- (High, BOM) R2, R3 (USB D+/D- series, intended 27 Ω) and R4 (VREG_AVDD RC filter, Raspberry Pi's reference: 33 Ω
  with 4.7 µF) have the value "27R" but the MPN/LCSC of a 0 Ω part (0603WAF0000T5E, C21189), in the current schematic
  and in the rev A BOM. JLCPCB assembles by LCSC number, so rev A was most likely built with 0 Ω links: USB without
  series termination and the regulator's analog supply unfiltered. Use a 27 Ω part (e.g. 0603WAF270JT5E) for
  R2/R3 and 33 Ω for R4.
- Otherwise per Raspberry Pi's guidance: 3.3 µH inductor, 12 MHz ABM8-272 with 15 pF and 1 k series, BOOTSEL via Q1.

## Colibri 8 rev C (working tree on branch rev-c) — ERC: 2 errors, 3 warnings, all leftovers of the decided changes
- (Cleanup) Label PWR_X0 dangling and the Comm Slot sheet pin POWER without a hierarchical label inside: left over from
  removing the comm-slot power switch (decided 2026-12-02). Remove both.
- (Cleanup) X8's hidden pin 74 POWER_3V3 is joined to +3V3 ("multiple net names", +3V3 wins): intended now that the
  comm slot is hard-wired; rename or unhide the pin's net to silence ERC.
- (OK) pin_to_pin: U5 ~WP and ~HOLD on +3V3 (a PWR_FLAG on the same net) — harmless.
- Carrier EEPROM U4 E1=+3V3, E2=GND → 0x52/0x53 as planned. Rev B errata are on the wiki page.
- (Site) The JSON still had rev A's "Isolated RS-485 interface"; replaced with the rev B features.

## Colibri Comm Ethernet rev A — ERC and DRC clean
- (Medium) GNDA has no connection to GNDD: GNDA (W5500 AGND pins 3/9/14/16/19/48, the VDDA decoupling, the EXRES1
  resistor R1, the centre-tap capacitors C17/C18 and the RJ45 shield) is its own net and its own copper island
  (F.Cu and B.Cu zones), with no net tie, 0 Ω or shared zone to GNDD (the In2.Cu plane). The LQFP-48 has no exposed
  pad, so AGND reaches GND only through the W5500 die. WIZnet's reference design joins AGND and GND. ERC/DRC cannot
  see it because they are two different nets. The bench module works, but analog return currents and ESD on the
  RJ45 shield have no low-impedance path to board ground. Join them (a net tie under the W5500, or one GND net).
- (OK) ~SCS = OR(~SPICS0, ~SPICS1, ~SPICS2) through the 74LVC1G332: the F1 conflict with the rev B carrier flash is
  known (colibri_carrier_noflash); rev C decodes the flash with ~SPICS2 inverted.
- (OK) PMODE[2:0] = 111 (auto-negotiation, all capabilities); 12.4 kΩ EXRES1; 49.9 Ω terminations and 3.3 Ω series per
  WIZnet's reference; RJ45 LEDs on LINKLED/ACTLED through 1.5 kΩ to 3.3 V; DUPLED and SPDLED unused.
- (OK) M24M01-R E1 = E2 = 0 → 0x50/0x51, ~WC tied low (writable).
