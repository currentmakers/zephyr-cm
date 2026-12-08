# Colibri hardware review, 2026-12-06 (last updated 2026-12-08)

This review follows [hardware-review-2026-12-04.md](hardware-review-2026-12-04.md).

**Method.** Each project was checked in its current KiCad working tree (KiCad 10, `kicad-cli`), on a scratch copy:
- the netlist was exported and compared with the one checked on 2026-12-06;
- ERC was run with all severities;
- DRC was run with schematic parity, all severities and `--refill-zones`.

Hardware facts come from the netlists. Part ratings come from the datasheet or the LCSC listing named. No KiCad file
was changed.

**Scope.**
- Every Colibri product in the shop data (`site_cm/public/data/products/products.json`), plus Pt100 and Comm Ethernet.
- DIU, DII, RS485I and RS485U were left out on 2026-12-06 because they had not changed. They have changed since, and
  are included in the 2026-12-07 re-check.
- **Out of this review for now** (designer's decision, 2026-12-07):
  - **DP1:** dropped from the product list for the time being, because of a supply issue with the pressure sensor.
  - **MCU7:** rev A boards are on the bench for testing. Its review items (VREG_FB not routed in the rev B working
    tree, R2–R4 carrying the 0 Ω part) are in the earlier revisions of this document and come back with the test
    results.
- **Site and wiki:** both get a complete update once this review is finished. Site-text items below are input for that
  update, not separate tasks.

**2026-12-07 re-check.** The designer's changes were verified against the netlists:
1. The yellow indicator LEDs are now XINGLIGHT XL-3216UYC-FB (C3646939) on every module that has them. The previous
   part, C3646935, is gone everywhere. DIU moved from Everlight C72038 to C3646939.
2. 2N7002 → AO3400A (C20917) where the MOSFET switches a 3.3 V circuit from a 3.3 V gate. See Cross-module for each
   transistor.
3. The SN74LVC1G parts on Colibri 8 (U12) and Pt1000 (U4/U5) now match their footprints.
4. The +12V slot rail on the Colibri 8 rev C is now 13.5 V (R88 = 20k).
5. Also: the Colibri 8 input surge clamp, the D1 upgrade and the RST_X0 pull-down; the slot-reset pull-ups removed on
   all STM32C071 modules; TRIAC1 back to an ordinary triac (Z0107MN); BOM fields filled in on several boards.

**Second 2026-12-07 re-check** (afternoon). All 20 projects were exported and checked again:
- the 47 pF parts on DIU and DII are replaced with 470 Ω (C23179);
- every STM32C071 module now uses the LQFP-32 "N" symbol with an LCSC number. PID1 moved from QFN-32 to LQFP-32;
- Colibri 8 D2 has its BOM data;
- the Pt1000 value fields are corrected;
- Comm Ethernet has a GNDA–GNDD net tie;
- the AQV, PID1, Pt1000 and TRIAC1 PCBs were updated from their schematics.

**Third 2026-12-07 re-check** (evening). The 18 projects in scope were exported and checked again. ERC and DRC have no
unexcluded items on any of them, and schematic parity is clean everywhere. Verified changes:
- **AIC:** a series PTC and a shunt clamp per channel; R11/R12 are 1.5 k. **The new clamps are mounted backwards
  (High), see AIC.**
- MCU2 and MCU6 HSE load capacitors are 12 pF.
- BOM data filled in: AIV D3/D4, AQV U1–U3, FET U1, and the STM32C071 MPN on PID1, DIU and RS485U.
- The RS485I/U stray power symbols are gone, and the DIU and Colibri 8 PCBs were updated from their schematics.

**2026-12-08 check of all 18 projects.** ERC and DRC have no unexcluded items, and every PCB matches its schematic. This
time the check went beyond the changes:
- every LCSC number was compared with its LCSC or JLCPCB listing;
- every capacitor's voltage rating was compared with its net;
- every P-MOSFET and unidirectional TVS was checked for orientation;
- RS485I, RS485U and DII got a full circuit review. Before, only their changes had been checked.

It found two crossed connections on RS485I that earlier checks had missed, reversed LED transistors on RS485I/U, and a 10 V
capacitor on the +12V rail of AIC and AIV. **All of these were fixed and re-checked the same day.** The summary table
shows what is left.

Items marked **Fixed (12-07)** were open on 2026-12-06 and are now resolved. Items marked **New (12-07)** were found in
a re-check.

Severity tags:
- **High**: wrong or unsafe as built.
- **Medium**: works, but outside a rating or likely to fail in the field.
- **Low**: margin or robustness.
- **BOM**: assembly data.
- **Info**: no change needed.
- **Site**: the shop page disagrees with the hardware.

## Summary (2026-12-08)

"PCB not synced" means that DRC parity reports field or value differences between the schematic and the PCB: the PCB
was not updated from the schematic (F8) after the last schematic edits.

| Module | Revision checked | ERC | DRC | Must fix before the next order |
|--------|------------------|-----|-----|--------------------------------|
| AIC | rev C (e42b54e + working tree) | 0 | 0 | none |
| Colibri 8 | rev C (branch `rev-c`, a532e6d + working tree) | 0 | 0 (6 courtyard overlaps excluded) | none |
| TRIAC1 | rev C (16bd4cf + working tree) | 0 | 0 | none |
| DII | rev B (5196ac3 + working tree) | 0 | 0 (4 excluded) | none |
| RS485I | rev A (3991489 + working tree) | 0 | 0 (4 excluded) | none |
| DIU | rev C (e3da051 + working tree) | 0 (2 excluded) | 0 (8 excluded) | none (ESD test on a prototype) |
| RS485U | rev B (af93110 + working tree) | 0 | 0 (8 excluded) | none |
| DIO1 | rev C (fe8c0fb + working tree) | 0 | 0 (16 excluded) | none |
| PID1 | rev C (5c69d4f + working tree) | 0 | 0 | none (look over the new LQFP-32 layout) |
| AQV | rev C (43f0d07 + working tree) | 0 (1 excluded) | 0 | none |
| Pt1000 | rev C (810568e + working tree) | 0 (1 excluded) | 0 | none |
| FET | rev C (8360657 + working tree) | 0 | 0 (8 excluded) | none (firmware: I2C address 0x20) |
| AIV | rev C (d551231 + working tree) | 0 | 0 | none |
| SSR | rev C (working tree) | 0 | 0 (4 excluded) | none |
| MCU2 | rev C (d972fbf + working tree) | 0 (3 excluded) | 0 (4 excluded) | none |
| MCU6 | rev B (a427fb1 + working tree) | 0 (2 excluded) | 0 (4 excluded) | none |
| Pt100 | rev A (working tree; not in the shop) | 0 | 0 | none |
| Comm Ethernet | rev B (2511695 + working tree) | 0 | 0 | none (thickness corrected to 0.8 mm, see below) |

## Released for production (2026-12-08)

The production files of all 18 boards were regenerated from the reviewed files, checked and pushed. For each board, the tag
and `master` point to the same commit. The copper gerbers of the six boards that had outdated zone fills (AIV, Colibri 8,
MCU6, RS485U, SSR, TRIAC1) match a fresh refill.

| Board | Tag | Commit | Board | Tag | Commit |
|---|---|---|---|---|---|
| Colibri 8 | `rev_C` | `5ba04d8` | MCU2 | `rev_C` | `62903f5` |
| AIC | `rev_C` | `efc9128` | MCU6 | `rev_B` | `54fb3b2` |
| AIV | `rev_C` | `5df431a` | PID1 | `rev_C` | `0874ca6` |
| AQV | `rev_C` | `5cf84e3` | Pt100 | `rev_A` | `1c88708` |
| Comm Ethernet | `rev_B` | `326d411` | Pt1000 | `rev_C` | `3a1a878` |
| DII | `rev_B` | `08e3620` | RS485I | `rev_A` | `df2f9a5` |
| DIO1 | `rev_C` | `6ffcd6d` | RS485U | `rev_B` | `c646fd1` |
| DIU | `rev_C` | `a3014ed` | SSR | `rev_C` | `577e194` |
| FET | `rev_C` | `535dba2` | TRIAC1 | `rev_C` | `0168c63` |

- **Fixed: Comm Ethernet board thickness.** It was set to 1.6 mm, while the M.2 edge connector needs 0.8 mm as on every
  other module. The PCB setup is corrected, the production files are regenerated (copper, drill, BOM and placement are
  unchanged), and the tag `rev_B` is moved to them.
- Comm Ethernet is now rev B. The sections below call it rev A because that was the revision in the file when it was
  reviewed.

## Cross-module

- **Fixed (12-07, second re-check). (High, BOM) LCSC C1671 is a 47 pF capacitor, not a 470 Ω resistor.**
  - DIU R1/R6/R11/R16 and DII R1/R4 (R6 was renumbered R4) are now 470 Ω, C23179 (0603WAF4700T5E). The rest of this
    item is kept for the old production BOMs.
  - C1671 is Samsung CL10C470JB8NNNC, 47 pF C0G 0603. The "470" in that part number is the capacitance code. DII
    even carries that MPN in the resistor's MPN field.
  - It is used as the 470 Ω LED series resistor on:
    - **DIU R1/R6/R11/R16**, which are in series with D1–D4;
    - **DII R1/R6**, which are in series with D1/D2.
  - Assembled with C1671, the indicator LEDs cannot light.
  - Fix: 470 Ω 0603, UNI-ROYAL 0603WAF4700T5E, **LCSC C23179** (a JLCPCB basic part).
  - C1671 is also in older production BOMs: `colibri_diu` RevA, rev_B and rev_C; `colibri_dii` RevA; `colibri_fet`
    rev_B; `colibri_ssr` rev_B; `colibri_relay` rev_A. If boards built from those BOMs have working LEDs, the
    assembler must have substituted the part. Check one built board.
- **Fixed (12-07). Slot reset levels on the rev C carrier.**
  - The external 10 k NRST pull-ups are gone on every STM32C071 module: PID1 R16, DIU R21, DII R10, RS485I R4 and
    RS485U R10.
  - Only the STM32's internal NRST pull-up is left. STM32 parts are typically 40 kΩ (25–55 kΩ); confirm in the
    STM32C071 datasheet. Against the carrier's 10 k pull-down (R97–R103), that gives about 0.55–0.94 V, below VIL
    (0.3 × VDD ≈ 1.0 V).
  - So a module is now held in reset until firmware drives RST_Xn high, and there is no back-feed into an unpowered
    module.
  - Firmware rule: enable PWR_Xn first, then release RST_Xn.
- **Fixed (12-07). Leading space in the LCSC field.** It is gone from every schematic. The AQV and PID1 PCBs still
  carry it until they are updated from the schematic (see their sections).
- **(Info, 12-07) Small N-MOSFETs after the 2N7002 → AO3400A change.** Both parts use the SOT-23 pinout
  1 = G, 2 = S, 3 = D. The cmlib `SOT-23_Rotated` footprint was checked on Colibri 8 Q24: pad 1 = gate, pad 2 = GND,
  pad 3 = drain.

  | Board | Ref | Part | Gate drive | Drain | Verdict |
  |---|---|---|---|---|---|
  | Colibri 8 | Q24 | AO3400A | U10 WDO, 10 k to 3.3 V | Q23 gate, 10 k to 3.3 V | correct |
  | Colibri 8 | Q3/Q6/…/Q21 | AO3400A (already) | PWR_Xn, 3.3 V | slot P-FET gate | correct |
  | Colibri 8 | Q22 | 2N7002 (kept) | LED_Status, 3.3 V | WS2812 DIN, 2k2 to +5V | **keep the 2N7002** |
  | Colibri 8 | Q23 | 2N7002 (kept) | 3.3 V through R94 | U9 EN, 10 k to Vin | **keep the 2N7002** |
  | DIU | Q1/Q3/Q5/Q7 | AO3400A | INx, 3.3 V logic | LED cathode resistor | correct |
  | DIU | Q2/Q4/Q6/Q8 | 2N7002KT1G (since 12-08) | terminal × 0.36 (100k/56k since 12-08) | INx, 3.3 V | correct |

  Why these are not AO3400A:
  - **Q22:** the WS2812 data edge rises through 2k2. The 2N7002's small output capacitance gives about 50 ns. An
    AO3400A (Coss tens of pF) would give a few hundred ns, which eats the WS2812 timing margin. At 2.3 mA, 3.3 V of
    gate drive is plenty for a 2N7002.
  - **Q23:** its drain sits on Vin through R78. That is up to about 42 V in normal operation and more during a surge,
    so it needs the 2N7002's 60 V; the AO3400A is only 30 V. It sinks 4.2 mA, and 3.3 V of gate drive is enough for
    that even with the 2N7002's maximum VGS(th) of 2.5 V.
  - **DIU Q2/Q4/Q6/Q8:** the gate comes from the field terminal through 100k/56k (10k/10k before 12-08). With 24 V on
    an input, the gate sees 8.6 V, and 15 V at a 42 V peak. The 2N7002KT1G allows ±20 V; the AO3400A only ±12 V.
- **Updated (12-07, second re-check). (BOM) STM32C071 variant: the MPN fields contradict the LCSC numbers.**
  - All five STM32C071 modules (PID1, DIU, DII, RS485I, RS485U) now use the LQFP-32 "KBTxN" symbol. Pin 20 is
    **VDDIO2** and is tied to +3V3. PID1 moved from UFQFPN-32 to LQFP-32 to match. All other PID1 pins kept their nets,
    and the exposed pad (pin 33) went away.
  - From the STM32C071 datasheet: on the **N** variant (STM32C071KxTxN) pin 20 is VDDIO2, the supply for some I/Os and
    for USB. On the plain variant, pin 20 is PC6, and VDDIO2 is joined to VDD inside the package.
  - LCSC numbers, checked on the LCSC pages:
    - **C41537403 = STM32C071KBT6N.** Used on PID1, DIU, RS485I and RS485U, but their MPN fields say STM32C071KBT6.
    - **C42116633 = STM32C071KBT6 (no N).** Used on DII, but its MPN field says STM32C071KBT6N.
  - Either part works on this footprint:
    - the N part needs pin 20 powered, and it is;
    - on the plain part, +3V3 lands on PC6. That is harmless as long as firmware never drives PC6 as an output.
  - Make the MPN match the LCSC number on each board. Preferably use one variant everywhere: the N part, which matches
    the symbol. Check LCSC stock before ordering.
  - **Fixed (12-08).** All five modules have C41537403 with MPN STM32C071KBT6N.
- **(Info, 12-08) LCSC stock to check before ordering.** JLCPCB keeps its own stock, so check there too.
  - Out of stock: STM32H735RGV6 (MCU6), WS2812B-B/T and the 0031.8201 fuse holder (Colibri 8), EL357N(C) (DII).
  - Nearly out: STM32C071KBT6N (3), STM32H562RGT6 (4), AR06BTDV1500 shunt (50, AIC), MCP1792-3302 (60, Colibri 8).
  - ISOW1432DFMR (RS485I): 16 in stock at about $140 each. Find another source.
  - MAX14906ATM+ (DIO1) and the inductors L1/L3 (Colibri 8) are no longer listed at LCSC, but JLCPCB lists them.
- **(BOM) M24M01-R is NRND at ST**, and it is the identity EEPROM on every module and on the carrier. It still works and
  is still stocked. Choose a pin- and address-compatible successor once, for all boards, before stock becomes a
  problem.
- **(Info) MCU modules use different 3.3 V contacts.** MCU2 uses X pins 2 and 4, and MCU6 uses only pin 2. The carrier joins pins 2, 4 and 72. One contact is enough for the current these modules draw, but
  connecting all three on every module costs nothing and halves the contact resistance.
- **(Info, 12-07) +12V is now 13.5 V on the rev C carrier.** Rev B carriers in the field stay at 12.05 V. Modules must
  work on both. Only AQV/PID1 care, for their 10 V output (see AQV).

## Colibri DIU rev C (working tree)

Changes since e3da051:
- D1–D4 are C3646939 (was Everlight C72038).
- The LED drivers Q1/Q3/Q5/Q7 are AO3400A.
- R21, the NRST pull-up, is removed.

Findings:
- **Fixed (12-07, second re-check).** R1/R6/R11/R16 (470 Ω, LED series) are now C23179. They were C1671, a 47 pF
  capacitor.
- **Fixed (12-07, third re-check).** U2's MPN now says STM32C071KBT6N, matching C41537403, and the PCB is updated from
  the schematic.
- **Changed (12-08). New input stage**, checked in the netlist on all four inputs:
  - +12V → D5/D6 (onsemi BAW56LT1G, C82478, common anode on +12V) → 10 k → terminal. +24 V on an input no longer feeds
    the +12V rail.
  - Terminal → 100 k → 2N7002KT1G gate, with 56 k to GND. The calculated switching point is 2.8–6.4 V at the terminal
    (Vth 1.0–2.3 V at 25 °C). The gate sees 3.2 V at 9 V in and 8.6 V at 24 V in, and reaches its ±20 V limit at 56 V in.
- **Done (12-08). Gate ESD protection: Q2/Q4/Q6/Q8 are onsemi 2N7002KT1G (C116584).**
  - Same SOT-23, 60 V and ±20 V as the 2N7002, with a 2 kV ESD rating on the gate.
  - No gate capacitors: there is no room for them, and the inputs must take pulses of 1–10 kHz. The MCU does the
    filtering.
  - Estimate for an 8 kV, 150 pF discharge: about a tenth of the 1.2 µC goes through the 100 k to the gate, the rest
    through the 10 k pull-up and the BAW56. Confirm with an ESD test on a prototype.
- **(Info, 12-08) Speed.** The module itself adds about 10 µs. Cable capacitance on the 10 k pull-up is the limit: at
  about 100 pF/m, 10 kHz works up to about 30 m.
- **(Firmware, 12-08) Filtering.** Each input is on a timer channel: IN1 PA8 = TIM1_CH1, IN2 PB3 = TIM2_CH2, IN3 PB4 =
  TIM3_CH1, IN4 PB5 = TIM3_CH2. Use the timer's digital filter for fast signals and software debounce for contacts.
  IN3 and IN4 share TIM3, so only one of them can clock its counter.
- **(Docs, 12-08) To state in the product documentation** (designer's decisions):
  - **Supported:** dry contacts, NPN / N-channel / open-collector outputs, isolated transistor outputs wired with + to
    termX and − to G0, and push-pull outputs up to 24 V.
  - **Not supported: PNP / P-channel outputs.** They source +24 V when on and float when off, and the pull-up makes
    both states read HIGH. Use a pull-down module (DID, planned) or DIO1.
    - Technical detail: an isolated output with both terminals free works whatever transistor is inside, if the
      polarity is right. The problem is an output whose one side is tied to +24 V.
  - **Not for long outdoor cables.** There is no TVS on the terminals (accepted); surge protection of such cables is
    the customer's responsibility.
- Final check (12-08): ERC has 2 pin-to-pin warnings and DRC 8 copper-edge clearances, all excluded. Nothing is
  unconnected, and the PCB matches the schematic.

## Colibri DII (working tree)

Changes since 5196ac3:
- D1/D2 are C3646939 (was C3646935).
- MF/MPN fields are filled in.
- R10, the NRST pull-up, is removed.
- U2 now has LCSC C42116633.

Findings:
- **Fixed (12-07, second re-check).** R1 and R4 (R6 renumbered; the nets are unchanged) are now 470 Ω, C23179. They
  were C1671, a 47 pF capacitor.
- **Fixed (12-08). (BOM)** U2 is C41537403, STM32C071KBT6N.
- **Full circuit review (12-08):** the optocoupler inputs, their reverse-protection diodes, the LED circuit and the slot
  wiring are correct.
- (Info) The working tree deletes `rev_B/` ERC/DRC report files (`git status`: D). Intended?
- ERC is 0. DRC: 4 copper-edge clearances, excluded. Parity is OK.

## Colibri RS485I and RS485U (working tree)

The only change is that the NRST pull-up is removed (RS485I R4, RS485U R10).

- **Fixed (12-07, third re-check). The stray power symbols** (RS485I GND `#PWR03`, RS485U +3V3) left by the removed
  pull-ups are deleted. ERC is clean on both.
- **Fixed (12-08). (BOM)** Both U3s are C41537403, STM32C071KBT6N, and RS485U's remaining MPN fields are filled in.

Found in the full circuit review on 2026-12-08:
1. **Fixed (12-08). (High) RS485I: the driver and receiver were crossed.**
   - U1 (ISOW1432) had Y (17) on b_term and Z (18) on a_term, but A (20) on a_term and B (19) on b_term.
   - TI's datasheet: Y and A are non-inverting, Z and B are inverting, and for half duplex Y is joined to A and Z to B.
   - The module transmitted with the opposite polarity to the one it receives.
   - Now Y and A are on a_term, and Z and B on b_term.
   - Rev A boards: the STM32 USART can invert TX only (TXINV), which is a possible workaround.
2. **Fixed (12-08). (High if SPI is used) RS485I: the slot's MOSI and MISO were crossed.** Now slot MOSI goes to PA7 and
   slot MISO to PA6, as on the other modules. Boards made before this can use I2C, but not SPI.
3. **Fixed (12-08). (Low) RS485I: GND1 is joined directly to GND.** The ferrite FB4 is removed, as TI requires.
4. **Fixed (12-08). (Low) The status-LED transistors were reversed on both boards** (RS485I Q1/Q2, RS485U Q1–Q4, AO3401A),
   so the LEDs could not turn off. Now +3V3 → 470 Ω → source, and drain → LED.
- RS485U: the transceivers, the PSM712 protection, the direction control and the slot wiring are correct.
- DRC: hole clearances, excluded. Parity is OK.

## Colibri TRIAC1 rev C: back to an ordinary triac (Z0107MN)

**Fixed (12-07).** The ACS108-8SN design (4cbf16e) was reverted (a886c5e), and 16bd4cf adds production files for the
new version:
- **D5–D8 are ST Z0107MN, LCSC C71218** (1 A, 600 V, IGT 5 mA in Q1–Q3, IH 10 mA, IL 10 mA, dV/dt 20 V/µs,
  (dV/dt)c 1 V/µs).
- **Topology** (the same as an earlier field-proven triac board with SST136K-600D):
  - MT2/tab = VAC;
  - MT1 = the terminal;
  - an LTV-3063 from VAC through 33 Ω to the gate;
  - 10 k from the gate to MT1;
  - no snubber.
- **Pinout:** pad 1 = MT1 (terminal), pads 2/4 (tab) = VAC, pad 3 = gate. Correct for the Z01 SOT-223.
- **G_4 (pin 40) is connected again,** so VAC uses four contacts.
- **The optocoupler LED resistors R1/R2/R5/R7 are 120 Ω** (were 220 Ω), for IFT margin at low temperature.

**Design notes for the 24 VAC loads.** From the ST Z01 datasheet (DS2116 Rev 14) and the Lite-On LTV-306X datasheet:
- **Quadrants:** the gate is fed from VAC, so it sees quadrants I and III only. IGT is reached within a few volts of
  each zero crossing.
- **Latching:** the triac latches once the load's instantaneous current exceeds IL (10 mA max at 25 °C, about ×1.3 at
  0 °C and about ×1.7 at −25 °C, from Fig. 5).
- **Loads below IL:** the load current flows through the LTV-3063 and the gate–MT1 junction instead. Its IH is 400 µA
  typ, and its output dissipation limit is 300 mW (no IT(RMS) rating). An 11–12 mA interface relay (Phoenix
  PLC-RSC-24UC/21, Finder 38.51) costs the optocoupler at most about 33 mW.
- **Commutation:** without a snubber, commutation is the limit for larger inductive loads. The Z0107's
  (dV/dt)c = 1 V/µs is specified at (dI/dt)c = 0.44 A/ms, which is a full 1 A load.
- **Rectifier-input loads:** loads that draw no current near the zero crossing can let the LTV-3063 drop out. It
  cannot re-fire above its inhibit voltage (20 V max). Bench-test that type of load.

Open items:
- **Fixed (12-08, working tree). PCA9536 source current.** The PCA9536 now sinks the optocoupler current: +3V3 → 120 Ω →
  LTV-3063 pin 1, pin 2 → OUTx.
  - Before, each pin sourced about 14–23 mA, against TI's recommended maximum IOH of 10 mA. The recommended maximum IOL
    is 25 mA.
  - Calculated: about 10.5–18 mA per pin, of which 8.9–16 mA is through
    the optocoupler (IFT 5 mA max).
  - The driver must write 0 for on and 1 for off. The output register powers up as all 1s, which is off.
- **Fixed (12-08, working tree). Indicator LEDs.** +3V3 → LED → 470 Ω (R3/R4/R6/R8, were 220 Ω) → OUTx, about 2 mA each.
  The MPNs of R1–R8 match their values and LCSC numbers, and the edge-clearance errors at the reverse-mount LEDs are
  excluded again.
- **Decided (12-08). Contact current.** Publish 500 mA per output and 2 A in total per module. The 2 A total still has to
  go into the site and wiki update.
  - VAC uses four G contacts and each terminal uses two. At 4 × 500 mA that is 0.5 A per G contact and 0.25 A per
    terminal contact.
  - Corrected 12-08: the G contacts are the limit, so connecting the third terminal contacts (pins 41/47/49/55) would
    not allow more.
- **Fixed (12-07, second re-check). PCB synced.** The working-tree PCB now matches the schematic, with DRC parity
  clean. The production files were regenerated on 12-08.
- **Fixed (12-07). (Site)** The shop JSON and the wiki page (Colibri_TRIAC1) now say Z0107MN, 500 mA max, and a
  minimum load of about 10 mA. The wiki also has small-load and rectifier-input notes, and the rev C schematic and
  renders were re-uploaded. The shop's render images in `site_cm` are still the December 2025 ones.

## Colibri Pt1000 rev C (working tree)

- **Fixed (12-07). U4/U5 footprint.** It is now SOT-353 / SC-70-5, matching LCSC C7840 (SN74LVC1G32**DCK**R). The
  pinout is the same as the SOT-23-5 version.
- **Fixed (12-07, second re-check).** The value field is now 74LVC1G32.
- **Fixed (12-07).** The passives now have MF/MPN in the schematic.
- **Fixed (12-07, second re-check).** The PCB is updated from the schematic, with DRC parity clean.
- (Info) The 2-wire measurement, Rref 3.9 k 0.1 %, CS decode and TVS are unchanged and fine. Cable resistance adds
  about 0.26 °C per ohm.

## Colibri 8 rev C (branch `rev-c`, a532e6d + working tree)

ERC is 0 and DRC is 0. Six courtyard overlaps are excluded on purpose. There are no unconnected pads, and schematic
parity is OK.

**Correction** to what was said during the 2026-12-06 session: ~IO_RESET does **not** float. All three MCU modules
pull it down with 10 k (MCU2 R4, MCU6 R4, MCU7 R5). So the TCA9548A and TCA6424A are held in reset until firmware
drives the line high, as intended.

Changes since a532e6d, all verified:
- **Fixed (12-07). RST_X0 pull-down:** R126 (10 k) from `/IO Expansion/RST_X0` to GND. The comm module is held in
  reset until firmware releases it.
- **Fixed (12-07). Input surge protection.**
  - D2 SMAJ40CA from G to G0, after F1. It clamps both polarities on the G bus that feeds every slot. If it fails
    short, F1 opens.
  - D1 is now **SS5200C (LCSC C43515)**, 200 V, 5 A, IFSM 150 A, VF 0.85 V at 5 A. That covers the reverse voltage
    during a negative surge: Vin (about 42 V) plus the TVS clamp (about 64 V). The B560C was 60 V.
  - Why 40 V: a lightly loaded 24 VAC transformer peaks at about 42 V. The SMAJ40CA's minimum breakdown voltage is
    44.4 V, while a 36 V part (40 V minimum) would conduct on every mains peak.
- **Fixed (12-07). U12** is SN74LVC1G04DBVR (C7827, SOT-23-5), matching its footprint.
- **Fixed (12-07). U14** has MF/MPN. The leading spaces are gone.
- **Done (12-07). +12V raised to 13.5 V:** R88 = 20k (C4184).
  - U11 (LMR62014, VFB 1.205/1.230/1.255 V) gives 1.23 × (1 + 120k/12k) = 13.53 V nominal, about 13.19–13.87 V worst
    case.
  - Loads on +12V: AIC/AIV LM358 supply; DIO1 MAX14906 VDD and VLED (the field supply VDD1–4 comes from G); the DIU
    input pull-ups; the carrier's D28 LED. They work at 13.9 V. C3 on AIC and AIV was only
    rated 10 V and has been replaced (12-08).
  - Boost headroom drops from about 0.58 A to about 0.50 A (D 0.60 → 0.65, ISW 1.8 A min).
- **Q24 is AO3400A.** Q22/Q23 stay 2N7002, which is correct; see Cross-module.

Findings:
1. **Fixed (12-07, second re-check). (BOM) D2 SMAJ40CA** now has Littelfuse SMAJ40CA, C223989. The PCB still lacks the
   MF field (parity warning); update the PCB from the schematic. **Third re-check:** the PCB is updated too.
2. **(Info, corrected 12-08)** U2 (MCP1792) is rated for 55 V operation and 70 V absolute maximum (transients). Positive
   surges after D1 are absorbed mostly by the 2.7 mF bulk capacitance, about +6 V for a 0.5 kV / 2 Ω line-to-line surge.
3. **(Docs)**
   - The net is still named "+12V".
   - The shop pages and `hardware-reference.md` say 12 V. Rev B carriers stay at 12.05 V.
4. **Closed (12-08).** The last open items of `carrier-rev-c-validation.md` §4:
   - **#8: fixed (12-08, working tree).** 22 Ω (C23345) in series with SCLK (R14) and MOSI (R17), after about 27 mm of track
     from X0. That is short compared with the edges (about 0.4 ns there and back). If the bus still rings, lower the MCU
     pin speed. No DNP I2C pull-ups: R42/R43 and R58/R59 (3k9) are fitted.
   - **#9: checked (12-08).** All J4 pads, holes and positions are identical to KiCad's own footprint for the JAE
     DX07S024WJ3R400. JAE's drawing itself could not be downloaded.
   - **#10: checked (12-08).** The HDC2010 is 67 mm from U9 and 150 mm from U2. The nearest heat source is the 3.3 V buck
     (U8, 22 mm; L1, 24 mm). Compare its reading with a reference thermometer on the first board.
5. **Fixed (12-08, working tree). R84, the ~WD_ENABLE pull-up,** is now fed from +3V3 instead of U2's watchdog-only 3.3 V, so
   it no longer feeds the unpowered U7 during a power cycle.
6. **Checked (12-08). Bulk capacitors: fine.** 4× 680 µF/63 V Panasonic EEEFK1J681AM (C178552), size K16.
   - The body is 18 mm in diameter and 16.5 mm high on a 19 mm base. Its terminals lie within the pads of `CP_Elec_18x17.5`;
     the 17.5 is only the height.
   - Ripple rating: 1690 mA at 100 kHz, × 0.75 at 120 Hz = about 1.27 A, somewhat less at 50 Hz. The load is about 0.4 A
     rms per capacitor at 15 W.
7. **(Docs)**
   - Fixed (12-08): `hardware-reference.md` §3a now has the MCP1792-3302 (3.3 V) watchdog supply. The AP7387-50 is rev B.
   - `carrier-rev-c-validation.md` §4.1 still sizes the bulk capacitors as 2× 910 µF.
8. **(Library)** cmlib `Colibri_IO_Slot` (10× GND) and `Colibri_MCU_Slot` (+3V3 pins 4/72) still have hidden
   power-input pins. Make them Passive, as was done for `Colibri_Comm_Slot`. The rule is that a hidden power-input pin
   creates a global net named after the pin.
9. **(Info) Live SPI lines into unpowered slots.** SCLK/MOSI (shared) and the I2C lines (behind the mux) reach
   unpowered slots, which can back-power modules through their ESD diodes. The slot bleeders R128–R134 limit how far
   the rail rises. Keep this in mind if a module draws power from the bus while it is off.
10. **Watchdog, reviewed 12-08. Two faults, both fixed in the schematic and PCB (working tree).**
    - The circuit: U10 STWD100NYWY3F, supplied from U2. WDI = WD_KICK (MCU AUX2), ~EN = ~WD_ENABLE (U7 P20).
      WDO → Q24 → Q23 → U9 EN, so a timeout cuts the 5 V buck. SW2 also pulls U9 EN low. The polarity is correct.
    - **(High) U9 EN is overdriven, also on rev B.** R78 (10 k) goes from Vin to EN. The TPS54560's EN clamp (5.8 V) may
      sink at most 150 µA, and EN's absolute maximum is 8.4 V. R78 can supply 1.8 mA at 24 V and 3.6 mA at 42 V.
      Fix: 470 k, which gives 43 µA at 24 V and 82 µA at 42 V. On rev B it is a one-resistor rework, postponed until the
      lab equipment has arrived.
    - **(High) The power cycle can end itself early.** When 3V3 falls, the MCU resets and ~IO_RESET goes low (10 k
      pull-down on the MCU module). U7 then releases P20, and R84 pulls ~EN up. The STWD100 ends its WDO pulse when ~EN
      goes high (10 µs minimum instead of 210 ms), so U9 can restart before the rails have discharged.
    - **Fixed (12-08, working tree), verified in the netlist and PCB:** R8 = 470 k (replaces R78), Q23 AO3400A, D3 1N4148W,
      C2 1 µF, R9 470 k, C3 10 µF, R10 220 Ω, R84 to +3V3, the bleeders R11 (+5V) and R12 (+3V3), and R13 10 k (0402,
      C25744) from WD_KICK to GND. Parity is clean and nothing is unrouted.
    - **Fixed (12-08, working tree). C4** (100 nF, C14663) from U9 EN to GND, about 5 mm from U9. With 470 k, EN is a
      high-impedance net on a long track to Q23 and SW2, and C4 keeps noise and ESD dips off it.
    - **The change:**

      | Part | Change |
      |---|---|
      | R78 | 10 k → 470 k (C23178) |
      | Q23 | 2N7002 → AO3400A (C20917). Its narrower VGS(th) sets the off-time. Only with R78 = 470 k. |
      | new diode | 1N4148W (C81598): anode on Q24 drain/R94, cathode on Q23 gate (splits the present net) |
      | new C, R | 1 µF (C15849) and 470 k (C23178), both from Q23 gate to GND |
      | R84 | supply end moves from U10 VCC to +3V3 |
      | new C | 10 µF (C19702) from U10 ~EN to GND |
      | new R | 220 Ω (C22962) between U7 P20 and U10 ~EN (R84 and the capacitor on the U10 side) |
      | new R | 1 k (C21190) from +3V3 to GND and from +5V to GND, to discharge the rails |
      | new R | 10 k (C25804) from WD_KICK to GND (WDI must not float) |

    - **Calculated timing:** after WDO ends, Q23 holds the buck off for another 0.45 s typical (0.24–0.75 s over
      AO3400A VGS(th) 0.65–1.45 V and capacitor tolerance), so about 0.65 s in total. The 10 µF keeps ~EN low for at
      least 28 ms, long enough to charge the 1 µF.
    - **No restart loop:** after WDO ends, ~EN must be high within tWD (1.12 s min). Worst case is about 0.75 s + 0.23 s,
      plus a few ms for the supplies to start.
    - **Firmware:** the watchdog is off after every MCU reset or power-up. Firmware arms it by driving P20 low after boot,
      then toggles AUX2 at least every 0.5 s (tWD 1.12–2.24 s). A hang during boot is not covered; use the MCU's internal
      watchdog for that.
    - **Verify on the first rev C board:** EN voltage at maximum Vin, +3V3 and +5V during the off-time, and the off-time.

11. **Fixed (12-08, working tree). D1 and the DIN-rail adapter screws.** D1 had been moved to between two DRA1 holes. It is
    now below the adapter, with its body about 4.8 mm from the centre of the lowest hole.

Checked and fine:
- G0 = GND through R7 (0 Ω 2512).
- Every slot's 3.3 V pins (2/4/72/74) are on the switched slot rail.
- C10 (C13832) is CL31B105KCHNNNE, 1 µF/100 V.
- I2C addresses: U4 0x52, U14 0x70, U7 0x22, U6 0x40.
- Bleeders, CS_EN pull-ups, flash /WP and /HOLD pull-ups are present.
- The comm slot is hard-wired to +3V3, as decided on 2026-12-02.
- Chip-select decode:
  - carrier flash = SLOT_CS low, SPICS1 low, SPICS2 high;
  - W5500 = all three low (Comm Ethernet U1 ORs them).

## Colibri FET rev C (TCA6408A, DMN10H220L, SMAJ58A; working tree)

The 2026-12-04 findings are fixed:
- U1 VCCP is now on +5V, so the gates are driven at 5 V.
- TVS1–4 (SMAJ58A) replace the D5–D8 path to G.
- 10 k gate pull-downs keep the outputs off at power-up.
- Each terminal now uses two contacts.

- **(Low) Contact current.** At 1 A per output, two contacts per terminal (a: 47/65, b: 49/67, c: 41/53, d: 43/55)
  carry about 0.5 A each. The third contacts (35/37 for a/b) are unused, and contact 38 (G0_1) is used. Adding the
  third contact per terminal gives margin.
- **(Info) Clamping.**
  - The SMAJ58A clamps inductive turn-off at about 64–94 V, below the DMN10H220L's 100 V. Coil current decays fast,
    and the energy goes into the TVS. That is fine for relay and valve coils at 1 A.
  - The SMAJ58A is not a freewheel diode. The site says "freewheel diode per output".
- **(Info) Gate circuit.** The gate pull-downs (R8/R10–R12) go to GNDPWR (= G0 on the carrier = GND through R7), which
  is fine.
- **Fixed (12-07, third re-check). (BOM)** U1 is now TI TCA6408APWR, C206177.
- **Fixed (12-08). (BOM)** The TVS1–TVS4 MPN is SMAJ58A.
- **(Firmware)** The I2C address is now 0x20 (TCA6408A, ADDR = GND) instead of 0x41 (PCA9536). The io_fet driver must
  change.
- **(Site)** The page still says IRLL110, PCA9536 at 0x41, "freewheel diode" and "DC only (revision B)". Update it for
  rev C: DMN10H220L, TCA6408A at 0x20, SMAJ58A clamp.
  - Rev C is still DC-only. On an AC carrier, the negative half-cycle conducts through the MOSFET body diode and the
    forward-biased SMAJ58A.

## Colibri AQV rev C (working tree)

Changed since the 2026-12-04 review:
- **REF3040 (4.096 V)** now supplies both MCP4725s from +5V, so the calibration no longer depends on the carrier's
  3.3 V rail.
- The output has **100 Ω inside the loop with a 1 nF local feedback capacitor**, which isolates cable capacitance.
- Gain: DAC 0–4.096 V → ÷2 → × (1 + 41.2k/10k = 5.12) gives 10.49 V full scale, 2.56 mV per count.
- **Fixed (12-07).** The leading spaces are gone from the schematic.

Findings:
- **(Medium → resolved on rev C carriers) 10 V at the terminal.**
  - The LM358's VOH (RL ≥ 10 kΩ) is V+ − 3 V min and V+ − 2 V typical, according to TI and onsemi. The 100 Ω in the
    loop adds 0.1 V at 1 mA. So 10.0 V needs V+ ≥ 13.1 V.
  - **Rev C carrier (13.19–13.87 V):** 10.0 V is guaranteed. The full 10.49 V scale is reached on a typical part.
  - **Rev B carrier (12.05 V):** about 8.9 V worst case, about 10 V typical.
  - **Decision (2026-12-07): keep the LM358 for now.** LCSC has no OPA2171 in stock. Revisit when it, or an
    equivalent rail-to-rail-output 36 V dual in SOIC-8, can be ordered. Reasons to switch, from the TI datasheets:
    - Top end: the output swings to within a few tenths of a volt of V+, so 10.49 V full scale works on any carrier.
    - 0 V end: the LM358 sinks only about 100 µA near V−, so a load that sources current (some 0–10 V inputs have a
      pull-up or bias network) lifts "0 V". The OPA2171 sinks milliamps (ISC −35 mA).
    - Offset: VOS max ±7 mV (LM358) vs ±1.8 mV (OPA2171). × 5.12 at the output, a negative offset gives a dead zone of
      up to about 36 mV, about 14 counts (LM358), vs about 9 mV, about 4 counts (OPA2171).
- **(Behaviour)** The MCP4725 power-on value is still the EEPROM value (mid-scale from the factory, so about 5.2 V
  with the new gain). Write 0 to the DAC EEPROM in manufacturing, or in the driver's init.
- **(Info) MCP4725 logic levels.** VDD is now 4.096 V, so VIH = 0.7 × VDD = 2.87 V. The 3.3 V I2C pull-ups clear that
  by 0.43 V, which is enough but not generous. SDA/SCL stay within VDD + 0.3 V.
- **(BOM)**
  - **Fixed (12-07, third re-check).** U1/U2 are Microchip MCP4725A0T-E/CH and U3 is onsemi LM358DR2G (C7950).
  - **Fixed (12-07, second re-check).** The PCB is updated from the schematic, so the leading spaces are gone there
    too.
- **(Site)**
  - The page says "Reference: Slot +3.3V supply" and "about 3.1 mV" resolution. Now it is REF3040 4.096 V and
    2.56 mV.
  - State that 10 V is guaranteed on a rev C carrier.

## Colibri PID1 rev C (working tree)

- The output stage matches the AQV: REF3040, MCP4725, ÷2, ×5.12, 100 Ω + 1 nF. So the AQV's **10 V swing** notes
  apply here too, and so does its **DAC power-on value**. Keep the LM358 for now (no OPA2171 stock); see AQV.
- **Fixed (12-07).** R16, the NRST pull-up, is removed (see Cross-module). The leading spaces are gone from the
  schematic.
- (Info) Output read-back: d_term → 30k/10k → PA2 (÷4). This lets the firmware see whether the output reaches its
  set value.
- (Low) U6B (the unused LM358 half) still has both inputs on GND and its output open.
- **Changed (12-07, second re-check). U4 is now STM32C071KBT6N in LQFP-32** (was UFQFPN-32 with no BOM data), LCSC
  C41537403.
  - Pin functions are identical, pin 20 = VDDIO2 = +3V3, and there is no exposed pad any more.
  - DRC is clean (0 unconnected, parity OK), so the larger package is placed and routed. Check the layout visually
    around the MCU, since it was redone.
  - **Fixed (12-08). (BOM)** U4 has C41537403 / STM32C071KBT6N.
- **Fixed (12-07, second re-check).** The PCB is updated from the schematic.

## Colibri AIV rev C (working tree)

- (Fixed on 12-06) R5/R6 are 1.5 k. With 24 V wired to an input by mistake, the clamp current into +3V3 is about 5 mA
  instead of the op-amp's short-circuit current.
  - The ADS1115's input impedance (about 710 kΩ differential at ±4.096 V) and 1.5 k give a gain error of about
    0.2 %, which calibration removes.
- **Fixed (12-07, third re-check). (BOM)** D3/D4 are GOODWORK SMAJ26A, C2848697.
- **Fixed (12-08). (Medium) The +12V capacitor was a 10 V part.** C3 (C19702) is replaced by C7, 1 µF/50 V (C15849).
- (Info) AIN0 measures +3V3. This can be used for a supply check.
- (Info) The LM358 supply is now 13.5 V on a rev C carrier. That gives more input headroom and changes nothing else.

## Colibri AIC rev C (working tree)

**Changed (12-07, third re-check): input protection per channel**, as discussed on 2026-12-07:
- A/B (as of 12-08): Aterm → **F2** (Littelfuse 1206L010/60WR, C2153714) → node A′ → R4 (150 Ω shunt) → Bterm, with
  **D6** (Littelfuse SMAJ10A, C148210) across R4. R1 senses at A′ and R3 at Bterm.
- C/D: Cterm → **F1** → node C′ → R2 → Dterm, with **D7** across R2. R8 senses at C′ and R6 at Dterm.
- Why it works: during a fault (shorted transmitter, 24 VDC or 24 VAC across the input), the clamp pulls amps through
  the PTC, so it trips quickly. Without the clamp, the 150 Ω shunt would limit the fault current to about 160 mA,
  below the 250 mA trip current, and the shunt would burn.
- The 1206L010/60 keeps 42 mA hold at 85 °C. The SMAJ10A leaks at most 5 µA at 10 V (0.03 % of the span, worst case);
  at the 3.75 V working maximum it is far lower.
- **Fixed (12-07, third re-check).** R11/R12 (op-amp output to the Schottky clamp) are 1.5 k, as on AIV.

Findings:
1. **Fixed (12-08). (High) D6 and D7 were mounted backwards.** Their cathodes are now on A′ and C′, the positive ends of
   the shunts.
2. **Fixed (12-08). (BOM)** D3 is Littelfuse SMAJ40CA, C223989.
3. **Fixed (12-08). (Low) Both front TVSs are now SMAJ40CA** (D3 and D4, C223989).
   - D4 was an SMAJ26CA (VBR 28.9 V min), which conducts on the peaks of a 24 VAC miswire (34–42 V). Nothing limits its
     current there, because it sits in front of the PTC. The SMAJ40CA (VBR 44.4 V min) does not conduct.
   - Its maximum clamping voltage (about 64.5 V) is above the PTC's 60 V rating, but only for microseconds during a
     surge.
4. **(Info) Readings clip at about 22 mA.** At 22 mA the shunt voltage reaches 3.3 V and the Schottky clamp starts
   conducting. NAMUR fault levels (≥ 21 mA) can still be detected; readings above about 22 mA clip.
5. **Fixed (12-08). (Medium) The +12V capacitor was a 10 V part.** C3 (C19702) is replaced by C9, 1 µF/50 V (C15849).
6. **New (12-08). (Docs) The shunt must be at the low end of the loop.** With the input at the +24 V end, the LM358's
   inputs sit at about 12 V, which is beyond their range on a rev B carrier and at the limit on rev C. C1/C7 (10 V) would
   also be overvoltage. State that Bterm and Dterm must be at or near GND.

## Colibri DIO1 rev C (unchanged)

- New on 12-06: the CRCEN solder jumper JP1 (default open: R6 pulls CRCEN low, so CRC is off).
- Unchanged:
  - VDD1–4 (field) = G on four contacts (19/21/23/40);
  - all three contacts per terminal;
  - 470 pF per output;
  - EN = slot ~RESET;
  - VL = +3V3;
  - REGEN open (internal 5 V regulator).
- (Info) MAX14906 VDD (pin 11) and VLED are on +12V, which is 13.5 V on a rev C carrier. That is within the VDD range.
- **Closed (12-07). TVS on the field supply.**
  - The MAX14906 datasheet says the integrated line-to-ground and line-to-line surge protection "only requires a TVS
    on VDD".
  - Here the field supply (VDD1–4 = G) is clamped on the carrier by D2, an SMAJ40CA.
  - (Info) ADI's FAQ states ±1 kV DOI-to-GND surge with an SMBJ36A on VDD. D2 is a smaller part (SMA, 400 W) with a
    higher clamping voltage (about 64.5 V at its rated pulse current, against 58.1 V for the SMBJ36A), and it sits on
    the carrier rather than next to the chip. Compare 64.5 V with the VDD absolute maximum in the datasheet.
- **(Info)** ~VDDOK is pulled up to +12V through R8 (24.9 k) and not routed to the slot. Supply status is available
  only over SPI.
- **Fixed (12-08). (BOM)** The C4 MPN field.
- **Fixed (12-08). (BOM)** R1–R4 are UNI-ROYAL 0603WAF5101T5E, C23186.
- **(Info) DC carrier only.** On an AC carrier, the field supply receives the raw AC on G.

## Colibri SSR rev C (working tree, unchanged)

- AQY212GSX (C415471) ×2.
- SMAJ40CA across a/b and c/d.
- AO3400A LED drivers with 10 k gate pull-downs.
- 330 Ω PhotoMOS LED resistors.
- XL-3216UYC-FB yellow, reverse-mounted.
- ERC and DRC are clean.

- (Info) Mapping: IO0 → U2 (a/b) and D1 "OUT1"; IO1 → U5 (c/d) and D2 "OUT2".
- (Info) The SMAJ40CA (VBR 44.4 V min) sits close to the AC peak of a lightly loaded 24 VAC transformer (about 42 V).
  This was accepted, given the AQY212GS's 60 V rating.

## Colibri MCU2 rev C and MCU6 (working tree)

Fixed on 12-06:
- ~Flash_CS pull-up: MCU2 R6, MCU6 R7.
- MCU6 now has an LSE (Q13FC135, 12.5 pF CL, with 20 pF caps, which is fine).

- **Fixed (12-07, third re-check). HSE load capacitors.** The X322516MLB4SI (C13738) is a 9 pF load crystal. The
  capacitors are now 12 pF (FH 0402CG120J500NT, C1547): MCU2 C9/C10, and MCU6 C1/C8 (which replace C18/C19). With
  about 3 pF stray, the load is 12/2 + 3 = 9 pF.
- (Info) MCU6 keeps 220 pF (C20) on VLXSMPS. MCU6 3.3 V uses X0 pin 2 only (see Cross-module).
- (Info) Both modules pull ~IO_RST down with 10 k (R4), as intended.
- (Firmware) The LSE drive level should suit a 12.5 pF crystal (STM32 LSEDRV medium-high).

## Colibri Pt100 rev A (not in the shop; PCB uncommitted; unchanged)

- One MAX31865, Rref 390 Ω 0.1 %.
- JP1 selects FORCE2 = a_term or GND (3-wire / 2- or 4-wire). JP2 bridges d to c.
- ERC and DRC are clean.
- (Low) The TVS (D3) is only across b–c (RTDIN+/−). The FORCE terminals a and d rely on the MAX31865's own ±45 V
  protection.
- (Info) For 2-wire, a and b must be joined at the terminals; no jumper does it.
- (BOM) JP1/JP2 have no BOM data, which is correct for solder jumpers.

## Colibri Comm Ethernet rev A (working tree)

- **Fixed (12-07, second re-check). GNDA is joined to GNDD (the slot ground) by NT1, a 0.5 mm net tie.**
  - Before, GNDA reached ground only through the W5500 die.
  - DRC and parity are clean. Check that NT1 sits under or next to the W5500's ground pins, so that return currents do
    not cross the split.
- Chip-select decode is consistent with the rev C carrier (see Colibri 8).

## Sources

- ST ACS108-8SN datasheet DS12893 Rev 2: <https://www.st.com/resource/en/datasheet/acs108-8sn.pdf>
- ST Z01 datasheet DS2116 Rev 14: <https://www.st.com/resource/en/datasheet/z01.pdf>
- Lite-On LTV-306X datasheet (LCSC C571216):
  <https://datasheet.lcsc.com/datasheet/pdf/da5f81fa64469f1f32e81a8f27ff73e1.pdf?productCode=C571216>
- TI PCA9536 datasheet: <https://www.ti.com/lit/ds/symlink/pca9536.pdf>
- TI LMR62014 datasheet: <https://www.ti.com/lit/ds/symlink/lmr62014.pdf>
- TI OPA2171 datasheet: <https://www.ti.com/lit/ds/symlink/opa2171.pdf>
- TI LM358 datasheet: <https://www.ti.com/lit/ds/symlink/lm358.pdf>
- LCSC C1671 (CL10C470JB8NNNC, 47 pF):
  <https://lcsc.com/product-detail/Multilayer-Ceramic-Capacitors-MLCC-SMD-SMT_SAMSUNG_CL10C470JB8NNNC_47pF-470-5-50V_C1671.html>
- LCSC C23179 (0603WAF4700T5E, 470 Ω): <https://www.lcsc.com/product-detail/C23179.html>
- LCSC C7840 (SN74LVC1G32DCKR): <https://www.lcsc.com/product-image/C7840.html?whichImg=0>
- LCSC C7827 (SN74LVC1G04DBVR):
  <https://www.lcsc.com/product-detail/Inverters_Texas-Instruments-SN74LVC1G04DBVR_C7827.html>
- LCSC C20917 (AO3400A): <https://www.lcsc.com/product-detail/C20917.html>
- LCSC C71218 (Z0107MN 5AA4): <https://www.lcsc.com/product-image/C71218.html>
- LCSC C43515 (SS5200C):
  <https://lcsc.com/product-detail/Schottky-Diodes_MDD-Microdiode-Semiconductor-SS5200C_C43515.html>
- LCSC C13738 (X322516MLB4SI, 9 pF): <https://www.lcsc.com/product-detail/C13738.html>
- LCSC C13832 (CL31B105KCHNNNE): <https://www.lcsc.com/product-detail/C13832.html>
- LCSC C178552 (EEEFK1J681AM): <https://www.lcsc.com/product-detail/C178552.html>
- ST STM32C071KB datasheet (VDDIO2 on the N variants): <https://www.st.com/resource/en/datasheet/stm32c071kb.pdf>
- LCSC C41537403 (STM32C071KBT6N): <https://www.lcsc.com/product-detail/C41537403.html>
- LCSC C42116633 (STM32C071KBT6): <https://www.lcsc.com/product-detail/C42116633.html>
- LCSC C223989 (SMAJ40CA, Littelfuse), used on SSR and Colibri 8 D2
- Littelfuse 1206L PTC datasheet (via LCSC C315892):
  <https://datasheet.lcsc.com/datasheet/pdf/a54e5411abf1153e443b4b285981f895.pdf?productCode=C315892>
- LCSC C2153714 (1206L010/60WR): <https://www.lcsc.com/product-detail/C2153714.html>
- LCSC C148210 (SMAJ10A, Littelfuse): <https://www.lcsc.com/product-detail/C148210.html>
- ADI MAX14906 FAQ (surge with SMBJ36A on VDD): <https://ez.analog.com/interface-isolation/a/documents/c/max14906atm-t-faq>
- LCSC C116584 (2N7002KT1G, onsemi): <https://www.lcsc.com/product-detail/C116584.html>
- LCSC C82478 (BAW56LT1G, onsemi): <https://www.lcsc.com/product-detail/C82478.html>
- TI ISOW1432 datasheet (half-duplex wiring, ground pins): <https://www.ti.com/lit/ds/symlink/isow1432.pdf>
- LCSC C19702 (CL10A106KP8NNNC, 10 V): <https://www.lcsc.com/product-detail/C19702.html>
- LCSC C15849 (CL10A105KB8NNNC, 50 V): <https://www.lcsc.com/product-detail/C15849.html>
