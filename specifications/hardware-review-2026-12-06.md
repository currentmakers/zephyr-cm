# Colibri hardware review, 2026-12-06

This review follows [hardware-review-2026-12-04.md](hardware-review-2026-12-04.md).

**Method.** Each project was checked in its current KiCad working tree (KiCad 10, `kicad-cli`):
- the netlist was exported;
- ERC was run with all severities;
- DRC was run with schematic parity and all severities. Where unfilled zones distorted the result, it was re-run on a copy with `--refill-zones`.

Hardware facts come from the netlists. Part ratings come from the datasheet or the LCSC listing named. No KiCad file
was changed.

**Scope.**
- Every Colibri product in the shop data (`site_cm/public/data/products/products.json`), plus Pt100 and Comm Ethernet.
- Left out on request, unchanged since the last review: DIU, DII, RS485I and RS485U. They appear only where a
  cross-module finding applies to them.

Severity tags:
- **High**: wrong or unsafe as built.
- **Medium**: works, but outside a rating or likely to fail in the field.
- **Low**: margin or robustness.
- **BOM**: assembly data.
- **Info**: no change needed.
- **Site**: the shop page disagrees with the hardware.

## Summary

| Module | Revision checked | ERC | DRC | Must fix before the next order |
|--------|------------------|-----|-----|--------------------------------|
| Colibri 8 | rev C (branch `rev-c`, a532e6d) | 0 | 0 (6 courtyard overlaps excluded) | RST_X0 pull. U12 BOM data. Input surge protection (decision). |
| TRIAC1 | rev C (4cbf16e, production files) | 0 (25 excluded) | 0 | **ACS108 pinout and gate drive (High)** |
| Pt1000 | rev C (810568e, production files) | 0 (1 excluded) | 0 | **U4/U5 package does not fit the footprint (High)** |
| MCU7 | rev B working tree (a0fd6bd) | 0 (5 excluded) | **2 unconnected, 2 dangling vias** | **VREG_FB not routed (High). R2–R4 are 0 Ω (High, from the last review).** |
| FET | rev C (8360657) | 0 (8 excluded) | 0 (8 excluded) | U1 BOM data. Site text. |
| AQV | rev C (43f0d07) | 0 (2 excluded) | 0 | 10 V swing margin. BOM fields. |
| PID1 | rev C (5c69d4f) | 0 | 0 | Same output-stage margin as AQV. U4 BOM data. |
| AIV | rev C (d551231) | 0 | 0 | D3/D4 BOM data. |
| AIC | rev C (e42b54e, unchanged) | 0 | 0 | (open from the last review) |
| DIO1 | rev C (fe8c0fb) | 0 | 0 (16 excluded) | (VDD TVS to confirm) |
| SSR | rev C (working tree, uncommitted) | 0 | 0 (4 excluded) | Site text |
| MCU2 | rev C (d972fbf) | 0 (3 excluded) | 0 (4 excluded) | HSE load capacitors |
| MCU6 | rev A+ (a427fb1) | 0 (2 excluded) | 0 (4 excluded) | HSE load capacitors |
| DP1 | rev B (178feef, unchanged) | 2 warnings (library) | 3 warnings (footprint differs from library) | Library housekeeping only |
| Pt100 | rev A (working tree, PCB uncommitted; not in the shop) | 0 | 0 | none |
| Comm Ethernet | rev A (2511695, unchanged) | 0 | 0 | GNDA/GND join (open from the last review) |

## Cross-module

- **(BOM) M24M01-R is NRND at ST**, and it is the identity EEPROM on every module and on the carrier. It still works and
  is still stocked. Choose a pin- and address-compatible successor once, for all boards, before stock becomes a
  problem.
- **(Info) Slot reset levels on the rev C carrier.**
  - Rev C pulls RST_X1–7 **down** with 10 k (R97–R103).
  - The modules with an STM32C071 pull their ~RESET (NRST) **up** with 10 k: PID1 R16, and also DIU R21, DII R10,
    RS485I R4 and RS485U R10. The STM32's internal NRST pull-up adds to this.
  - While the TCA6424A pin is still an input, the line therefore sits near 1.7–1.9 V, between VIL and VIH. This is
    harmless only because PWR_Xn is pulled down too, so the slot is unpowered whenever RST_Xn floats.
  - **Firmware rule:** drive RST_Xn low before enabling PWR_Xn. Release reset only after the slot rail is up. Keep
    RST_Xn low while a slot is off, so the expander does not back-feed about 0.33 mA through the module's pull-up
    into its unpowered rail.
- **(Info) MCU modules use different 3.3 V contacts.** MCU2 uses X pins 2 and 4, MCU6 uses only pin 2, and MCU7 uses
  only pin 72. The carrier joins pins 2, 4 and 72. One contact is enough for the current these modules draw, but
  connecting all three on every module costs nothing and halves the contact resistance.
- **(BOM) Leading space in the LCSC field:**
  - AQV: C1–C2, C4–C7 (`" C15849"`) and U1/U2 (`" C144198"`);
  - PID1: C4, C5, C7, C11 and U3;
  - Colibri 8: U14 and Q22–Q24.

  The JLCPCB BOM match can fail on these. The cause is probably one library or field template; fix it there.

## Colibri TRIAC1 rev C: ACS108-8SN replaces Z0103MN

The snubber parts are gone (C2–C5, R17–R20). The triacs are now ST ACS108-8SN overvoltage-protected AC switches
(LCSC C672301). The ACS108 needs no snubber or varistor, so the choice of part is good. The way it is connected is
not.

**(High) The pinout is wrong.**
- ACS108-8SN SOT-223 pinout, from the ST datasheet (DS12893): **1 = OUT, 2 = COM (and the tab), 3 = G**.
- The schematic uses a generic triac symbol: pin 1 = G, pin 2 = A2, pin 3 = A1.
- On the PCB, for D5–D8:
  - pad 1 (OUT) is on the optotriac/gate net (`Net-(D5-G)`);
  - pad 2/tab (COM) is on VAC;
  - pad 3 (**G**) is on the load terminal (a/c/b/d_term).
- So the load connects to the gate of every switch, and the gate drive connects to the output. This is in the rev C
  BOM and production files.

**(High) The gate drive does not suit an ACS.**
- The ACS108 triggers only with a **negative gate current flowing out of G** (quadrants II and III; IGT 10 mA max).
  COM goes to the mains side and OUT to the load.
- The driver circuit is still the one for an ordinary triac: LTV-3063 from VAC through 33 Ω to the gate, and 10 k from
  the gate to the load terminal. With COM = VAC, a conducting optotriac only ties G to COM, which gives no gate
  current. The 10 k to OUT supplies at most about 3 mA, and only in one half-cycle.
- ST's application circuit drives G directly from a controller whose supply is referenced to COM. Nothing on the
  module is referenced to G (VAC).
- Choose one of two routes:
  - **(a)** Go back to Z0103MN with the 100 Ω + 22 nF snubber from the last round. Use **100 V** capacitors; the
    CL10B223KB8NNNC chosen then is 50 V.
  - **(b)** Keep the ACS108 and redesign the gate drive for negative gate current, following ST's optotriac
    application note. Bench-test it in both half-cycles before ordering.
- If you keep the ACS108, give it its own symbol with pins COM/G/OUT so that the pin mapping is visible in the
  schematic.

**(Medium) Contact current.**
- VAC reaches the module on three G contacts (J1 19/21/23; G_4 on pin 40 is not used). Each output uses two
  terminal contacts.
- At the ACS108's 0.8 A rating, four outputs draw 3.2 A, about 1.07 A per G contact. That is above the roughly
  0.5 A typical for an M.2 contact.
- At the published 500 mA per output, it is 0.67 A per contact.
- Connect pin 40 as well, and use the third contact per terminal (a: 47, b: 49, c: 41, d: 55), as on DIO1.

**(Low) PCA9536 drive current.**
- Each PCA9536 pin sources the optotriac LED (220 Ω, about 9 mA) and the indicator LED (220 Ω, about 6 mA). That is
  about 15 mA per pin and 60 mA in total.
- Check the PCA9536 VOH at 15 mA against the LTV-3063's IFT (5 mA max, which rises at low temperature).
- The margin is reasonable at 25 °C. A 330 Ω on the indicator LED would leave more current for the optotriac.

**(Site)**
- The page says "Z0103MN" in the features and specifications.
- Publish the current rating that the final switch and the contacts support.

## Colibri Pt1000 rev C

**(High) U4/U5 will not fit the board.**
- The OR gates were changed from AHCT to LVC (good). The value is still "74AHCT1G32".
- The LCSC number **C7840 is SN74LVC1G32DCKR**, an SC-70-5 part (DCK, 0.65 mm pitch), but the footprint is
  **SOT-23-5** (0.95 mm pitch).
- Use **SN74LVC1G32DBVR (LCSC C10096)**, which has the same pinout in SOT-23-5. Correct the value field too.
- This is in the rev C BOM (`rev_C/colibri_pt1000-rev_C-bom.csv`).

Other items:
- (BOM) The passives have LCSC numbers only, with no MPN or manufacturer.
- (Info) The 2-wire measurement, Rref 3.9 k 0.1 %, CS decode and TVS are unchanged and fine. Cable resistance adds
  about 0.26 °C per ohm.

## Colibri MCU7: rev B working tree

**(High) U2 pad 50 (VREG_FB) is not connected to +1V1.**
- DRC (zones refilled) reports two unconnected items at U2.50: a track on B.Cu and a track on In2.Cu. The +1V1 vias
  at (166.2, 85.8) and (167.8, 90.07) are dangling.
- VREG_FB is the regulator's feedback input. Without it, the 1.1 V core regulator runs unregulated.
- The regression came in with commit a0fd6bd ("Fixed mistakes in Rev A"). The layouts at cb76052 (rev A), 3d0d329
  and dab8a61 are DRC-clean.
- The `rev_A/` gerbers predate it (dab8a61), so boards already built are not affected.

**(High, BOM) R2/R3 (USB series) and R4 (VREG_AVDD filter) are still 0 Ω parts.**
- They carry the 0 Ω part's LCSC number, C21189 (0603WAF0000T5E), under the value "27R". This is unchanged since the
  last review.
- Fix: R2/R3 = 27 Ω (0603WAF270JT5E); R4 = 33 Ω, per Raspberry Pi's reference.

Other items:
- (Info) The RP2350 circuit is otherwise per Raspberry Pi: 3.3 µH inductor; ABM8-272 with 15 pF and 1 k; BOOTSEL via
  Q1; ~IO_RST pulled down with 10 k (R5).
- (Info) The QFN-60 footprint differs from the KiCad library copy (warning only).

## Colibri 8 rev C (branch `rev-c`, a532e6d)

ERC is 0 and DRC is 0. Six courtyard overlaps are excluded on purpose. There are no unconnected pads, and schematic
parity is OK. The netlist is identical to the one checked earlier today.

**Correction** to what I told you earlier today: ~IO_RESET does **not** float.
- All three MCU modules pull it down with 10 k (MCU2 R4, MCU6 R4, MCU7 R5).
- So the TCA9548A and TCA6424A are held in reset until firmware drives the line high. That is the intended behaviour,
  and no carrier pull-up is needed.

Findings:
1. **(Medium) RST_X0 (U7 P10 → X8.36, the comm slot reset) has no pull resistor.**
   - RST_X1–7 have pull-downs; RST_X0 does not. `carrier-rev-c-validation.md` §4 #4 already notes this.
   - The comm slot is now always powered, so the W5500 runs with its reset undefined until U7 is configured.
   - Fix: a 10 k pull-down, which holds the comm module in reset until firmware releases it. Or a pull-up, if the comm
     module should run straight away.
2. **(Medium, decision) The input has no surge clamp.**
   - Vin has the fuse, D1 (B560C) and 63 V capacitors, but no TVS.
   - The lowest-rated part on Vin is **U2, MCP1792 (55 V max)**. U9 (TPS54560) is rated 60 V.
   - The working window is tight. A lightly loaded 24 VAC transformer (28–30 VAC) puts about 42 V on Vin, yet Vin
     must stay below 55 V.
   - Fit a TVS after D1, or at least a footprint for one, chosen so that its clamping voltage at the expected surge
     current stays below 55 V.
3. **(BOM)**
   - U12 74LVC1G04 (SOT-553) has no LCSC or MPN, so JLCPCB will not place it. U12 is needed for the flash/W5500
     chip-select decode.
   - U14 has no MPN.
   - For the leading spaces, see Cross-module.
4. **(Open, plan)** These items in `carrier-rev-c-validation.md` §4 are still open:
   - **#8:** footprints for SPI series termination near X0 and DNP I2C pull-ups. None are present.
   - **#9:** check the J4 footprint (JAE DX07S024WJ3R400) against JAE's drawing.
   - **#10:** HDC2010 placement and thermal separation from U2/U9.
5. **(Check) R84, the ~WD_ENABLE pull-up, is fed from U2's watchdog-only 3.3 V.**
   - U7 P20 drives the same line from main +3V3. While main 3V3 is off during a watchdog power cycle, R84 pushes up
     to 0.33 mA into an unpowered U7 pin.
   - Confirm that the TCA6424A tolerates this. If it does not, add a series resistor or a diode.
6. **(Check) Bulk capacitors.**
   - The board has 4× 680 µF/63 V Panasonic EEEFK1J681AM (C178552).
   - The footprint is `CP_Elec_18x17.5`, while LCSC lists the part as 18 × 16.5 mm; check that it fits.
   - I did not find the datasheet ripple rating. The load is about 0.4 A rms per capacitor at 15 W.
7. **(Docs)**
   - `hardware-reference.md` line 151 names an AP7387-50 (5 V) for the watchdog supply. The schematic has U2
     MCP1792-3302 (3.3 V).
   - `carrier-rev-c-validation.md` §4.1 still sizes the bulk capacitors as 2× 910 µF.
8. **(Library)** cmlib `Colibri_IO_Slot` (10× GND) and `Colibri_MCU_Slot` (+3V3 pins 4/72) still have hidden
   power-input pins. Make them Passive, as was done for `Colibri_Comm_Slot`. The rule is that a hidden power-input pin
   creates a global net named after the pin.
9. **(Info) Live SPI lines into unpowered slots.** SCLK/MOSI (shared) and the I2C lines (behind the mux) reach
   unpowered slots, which can back-power modules through their ESD diodes. The slot bleeders R128–R134 limit how far
   the rail rises. Keep this in mind if a module draws power from the bus while it is off.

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

## Colibri FET rev C (TCA6408A, DMN10H220L, SMAJ58A)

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
- **(BOM)** U1 TCA6408APW has no LCSC or MPN.
- **(Firmware)** The I2C address is now 0x20 (TCA6408A, ADDR = GND) instead of 0x41 (PCA9536). The io_fet driver must
  change.
- **(Site)** The page still says IRLL110, PCA9536 at 0x41, "freewheel diode" and "DC only (revision B)". Update it for
  rev C: DMN10H220L, TCA6408A at 0x20, SMAJ58A clamp.
  - Rev C is still DC-only. On an AC carrier, the negative half-cycle conducts through the MOSFET body diode and the
    forward-biased SMAJ58A.

## Colibri AQV rev C

Changed since the last review:
- **REF3040 (4.096 V)** now supplies both MCP4725s from +5V, so the calibration no longer depends on the carrier's
  3.3 V rail. This was the Medium item, and it is fixed.
- The output now has **100 Ω inside the loop with a 1 nF local feedback capacitor**, which isolates cable
  capacitance. This was the Low item, and it is fixed too.
- Gain: DAC 0–4.096 V → ÷2 → × (1 + 41.2k/10k = 5.12) gives 10.49 V full scale, 2.56 mV per count.

- **(Medium) 10 V at the terminal is not guaranteed.**
  - The LM358's VOH (RL ≥ 10 kΩ) is V+ − 3 V min and V+ − 2 V typical, according to TI and onsemi.
  - On +12 V this gives 9 V min and about 10 V typical. Less if the +12 V boost runs low, or the load is below 10 kΩ.
  - Full scale 10.49 V therefore saturates first, and 10 V is reached only on a typical part.
  - Options: a rail-to-rail-output 36 V dual op amp (e.g. OPA2171, same SOIC-8 pinout), or a higher op-amp supply.
- **(Behaviour)** The MCP4725 power-on value is still the EEPROM value (mid-scale from the factory, so about 5.2 V
  with the new gain). Write 0 to the DAC EEPROM in manufacturing, or in the driver's init.
- **(Info) MCP4725 logic levels.** VDD is now 4.096 V, so VIH = 0.7 × VDD = 2.87 V. The 3.3 V I2C pull-ups clear that
  by 0.43 V, which is enough but not generous. SDA/SCL stay within VDD + 0.3 V.
- **(BOM)**
  - U1/U2 (MCP4725A0) and U3 (LM358, C7950) have no MPN or manufacturer.
  - For the leading spaces, see Cross-module.
- **(Site)** The page says "Reference: Slot +3.3V supply" and "about 3.1 mV" resolution. Now it is REF3040 4.096 V and
  2.56 mV.

## Colibri PID1 rev C

- The output stage now matches the new AQV: REF3040, MCP4725, ÷2, ×5.12, 100 Ω + 1 nF. So the AQV's **10 V swing
  margin** applies here too (Medium), and so does its **DAC power-on value**.
- (Info) Output read-back: d_term → 30k/10k → PA2 (÷4). This lets the firmware see whether the output reaches its
  set value.
- (Low) U6B (the unused LM358 half) still has both inputs on GND and its output open. Unchanged since the last review.
- (BOM) U4 STM32C071KBUx still has no LCSC or MPN.
- (Info) Slot reset: see Cross-module (R16 pull-up against the carrier pull-down).

## Colibri AIV rev C

- (Fixed) R5/R6 are now 1.5 k. With 24 V wired to an input by mistake, the clamp current into +3V3 is about 5 mA
  instead of the op-amp's short-circuit current.
  - The ADS1115's input impedance (about 710 kΩ differential at ±4.096 V) and 1.5 k give a gain error of about
    0.2 %, which calibration removes.
- (BOM) D3/D4 (SMAJ26A) have no LCSC, MPN or manufacturer. The AQV uses SMAJ26A as C148225.
- (Info) AIN0 measures +3V3. This can be used for a supply check.

## Colibri AIC rev C (unchanged since 2026-09-04)

The findings from the last review are still open:
- **(Medium) No current limit on the 150 Ω 1206 shunt.** A 24 V supply wired straight across an input puts 3.8 W into
  the shunt, and the SMAJ26CA does not clamp at 24 V. Add a PTC (about 50 mA hold) in series.
- **(Low) The op-amp clamp resistors R11/R12 are 100 Ω.** This is the same weakness that was fixed on AIV with 1.5 k.
  - When an input is overdriven, the LM358 output (up to about 10.5 V) pushes up to its short-circuit current through
    the Schottky into +3V3.
  - Use 1.5 k, as on AIV.
- **(Info) Readings clip at about 22 mA.** At 22 mA the shunt voltage reaches 3.3 V and the Schottky clamp starts
  conducting. NAMUR fault levels (≥ 21 mA) can still be detected; readings above about 22 mA clip.

## Colibri DIO1 rev C

- New: the CRCEN solder jumper JP1 (default open: R6 pulls CRCEN low, so CRC is off).
- Unchanged:
  - VDD (field) = G on four contacts (19/21/23/40);
  - all three contacts per terminal;
  - 470 pF per output;
  - EN = slot ~RESET;
  - VL = +3V3;
  - REGEN open (internal 5 V regulator).
- **(Check) Is a TVS on VDD required?**
  - VDD has 4× 1 µF/100 V but no TVS.
  - Check whether the MAX14906 datasheet's surge guidance requires one on VDD for IEC 61000-4-5. I could not confirm
    it from the sources I reached.
  - If it does, fit an SMAJ/SMBJ 36 V class part from VDD to GND. It is cheap insurance on a field supply anyway.
- **(Info)** ~VDDOK is pulled up to +12 V through R8 (24.9 k) and not routed to the slot. Supply status is available
  only over SPI.
- **(BOM)** The C4 MPN field reads "Samsung Electro-Mechanics CL31B106KBHNNNE": the manufacturer is repeated in it.
- **(Info) DC carrier only.** On an AC carrier, VDD receives the raw AC on G.

## Colibri SSR rev C (working tree, uncommitted)

Reviewed in detail earlier in this session:
- AQY212GSX (C415471) ×2.
- SMAJ40CA across a/b and c/d.
- AO3400A LED drivers with 10 k gate pull-downs.
- 330 Ω PhotoMOS LED resistors.
- XL-3216UYC-FB yellow, reverse-mounted.
- ERC and DRC are clean.

- (Info) Mapping: IO0 → U2 (a/b) and D1 "OUT1"; IO1 → U5 (c/d) and D2 "OUT2".
- (Info) The SMAJ40CA (VBR 44.4 V min) sits close to the AC peak of a lightly loaded 24 VAC transformer (about 42 V).
  This was accepted, given the AQY212GS's 60 V rating.
- **(Site)** The page says AQY212GSZ and 80 mA max. The AQY212GS is rated 1.0 A at 25 °C, derating to about 0.65 A at
  85 °C. Publish the current you decide on, for example 0.5 A.

## Colibri MCU2 rev C and MCU6

The previous findings are fixed:
- ~Flash_CS pull-up: MCU2 R6, MCU6 R7.
- MCU6 now has an LSE (Q13FC135, 12.5 pF CL, with 20 pF caps, which is fine).

- **(Low) HSE load capacitors are too large.**
  - The X322516MLB4SI (C13738) is a **9 pF** load crystal according to the LCSC and JLCPCB listings. MCU2 (C9/C10)
    and MCU6 (C18/C19) use 20 pF.
  - With about 3 pF stray, the effective load is about 13 pF instead of 9 pF. The oscillator runs a few tens of ppm
    slow and with less start-up margin.
  - Harmless for USB FS (±2500 ppm), but worth matching: **12 pF** (2 × (9 − 3)).
- (Info) MCU6 keeps 220 pF (C20) on VLXSMPS. MCU6 3.3 V uses X0 pin 2 only (see Cross-module).
- (Info) Both modules pull ~IO_RST down with 10 k (R4), as intended.
- (Firmware) The LSE drive level should suit a 12.5 pF crystal (STM32 LSEDRV medium-high).

## Colibri DP1 rev B (unchanged since 2026-06-21)

- SM7391 and M24M01 on the slot I2C. No issues.
- (Library) ERC: `SM739x` is not in cmlib, and `M24M01` differs from the library copy. DRC: three footprints differ
  from their library copies.
- (BOM) C1/C2 and DP1 have no MPN.

## Colibri Pt100 rev A (not in the shop; PCB uncommitted)

- One MAX31865, Rref 390 Ω 0.1 %.
- JP1 selects FORCE2 = a_term or GND (3-wire / 2- or 4-wire). JP2 bridges d to c.
- ERC and DRC are clean.
- (Low) The TVS (D3) is only across b–c (RTDIN+/−). The FORCE terminals a and d rely on the MAX31865's own ±45 V
  protection.
- (Info) For 2-wire, a and b must be joined at the terminals; no jumper does it.
- (BOM) JP1/JP2 have no BOM data, which is correct for solder jumpers.

## Colibri Comm Ethernet rev A (unchanged since 2026-09-03)

- **(Medium, open) GNDA has no connection to GND on the board.**
  - GNDA is a separate net and copper island: W5500 AGND pins, VDDA decoupling, EXRES1, the centre-tap capacitors and
    the RJ45 shield.
  - It reaches GND only through the W5500 die. Join them with a net tie under the W5500, or make it one GND net.
- Chip-select decode is consistent with the rev C carrier (see Colibri 8).

## Sources

- ST ACS108-8SN datasheet DS12893 Rev 2: <https://www.st.com/resource/en/datasheet/acs108-8sn.pdf>
- LCSC C7840 (SN74LVC1G32DCKR): <https://www.lcsc.com/product-image/C7840.html?whichImg=0>
- LCSC C10096 (SN74LVC1G32DBVR): <https://www.lcsc.com/product-detail/C10096.html>
- LCSC C13738 (X322516MLB4SI, 9 pF): <https://www.lcsc.com/product-detail/C13738.html>
- LCSC C13832 (CL31B105KCHNNNE): <https://www.lcsc.com/product-detail/C13832.html>
- LCSC C178552 (EEEFK1J681AM): <https://www.lcsc.com/product-detail/C178552.html>
