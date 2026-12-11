# Colibri hardware review, 2026-12-09: Comm LoRa, Comm WiFi, Comm RS485, Relay, Connect

This review adds the five boards that were not in [hardware-review-2026-12-06.md](hardware-review-2026-12-06.md).
MCU7 stayed out until it had been tested on the bench; rev B is reviewed in its own section (2026-12-10).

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

This table is the state on 2026-12-09. The sections below follow the fixes in order. The last dated one,
"Production files before the JLCPCB order", gives the released tags of all 24 products in the December order.

## Re-check after the designer's fixes (same day)

All five boards were exported and checked again from their working trees, together with RS485U and RS485I for the
PSM712 change. The findings below keep their numbers; this section gives their status.

| Board | ERC | DRC | Fixed | Still open |
|---|---|---|---|---|
| Comm LoRa | 0 | 0 | BOOT0 on CTRL with R1 10 kΩ to GND; C1 10 µF at VDD (about 2 mm from pin 24) | 3.3 V pins 4/72/74; U1 MPN/LCSC (value is a placeholder, `RAK3172-xx-8-SM-xI`); serial-port note wording |
| Comm WiFi | 0 | 0 | I2C (58 = SDA); C3 10 µF added | GPIO8 pull-up (Medium), GPIO2 pull-up; SPI/ESP-Hosted wiring (Design); WROOM-02U; 3.3 V pins 4/72/74; U1 MPN/LCSC |
| Comm RS485 | 0 | 0 | UART (slot 40 → D, R → slot 42); I2C; R1 10 kΩ DIR to GND; D1 PSM712 (pins 1/2 on A/B, pin 3 on the isolated ground) | 3.3 V pins 4/72/74 |
| Relay | 22 warnings | 3 silk overlaps (new) | coil (+5 V on pin 1, Q2/D2 on pin 8); R2/R3 470 Ω (C23179); D1 XL-3216UYC-FB (C3646939) | stale ERC exclusions; one slot contact per terminal; Q1/Q2 MPN; K1 duplicate LCSC field; D2 → 1N4148WT (see follow-up); NC terminal |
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

## Follow-up, 2026-12-10

**Connect.**
- *I2C (finding 1):* dropped. Connect is only for SWD flashing and UART output; module EEPROMs are programmed
  elsewhere.
- *UART (finding 2): still crossed.* The schematic now gives the `T_TX`/`T_RX` global labels the opposite shape
  (input/output), but that changes no connection: the netlist is identical. Connect's TX (PA2, USART2_TX) is still on
  slot pin 59, where DII, DIU and RS485I have their own TX (PA0/PA2). The carrier doesn't connect pins 59/61, so the
  direction only matters between Connect and the module. To fix it, connect PA2 to pin 61 and PA3 to pin 59 at X1, and
  swap PID1, the only module with its RX on pin 59.
- *LDO (finding 3):* the AMS1117 datasheet asks for a 22 µF tantalum output capacitor: it relies on the capacitor's ESR
  for stability. C5 is a 10 µF X5R 0805, about 6 µF at 3.3 V DC bias, with an ESR of a few mΩ. That is the condition
  under which it can oscillate. Rather than adding a tantalum, **replace U2 with the TLV1117LV33DCYR** (TI, LCSC
  C15578). It is stable with a 1 µF ceramic, has the same SOT-223 pinout (1 GND, 2 OUT, 3 IN, tab OUT), a 1 A rating
  and a 5.5 V maximum input, and costs about $0.21. C4 and C5 stay as they are.

**Relay, D2.** Replace BAV116T-7 with a **1N4148WT** in the same SOD-523 footprint: onsemi 1N4148WT, LCSC C232841
(about 196k in stock). It is a flyback diode for a 21 mA coil, so 75 V and 150 mA are ample. The BAV116's low leakage
brings nothing here.

**Comm RS485, 3.3 V pins.** One contact is enough by the numbers. At VDD = 3.3 V, the ISOW1432's converter draws at most
163 mA (54 Ω bus load, 12 Mbps), 125 mA driving a 120 Ω load and 27 mA receiving. With the EEPROM, that is below
170 mA against 0.5 A per contact. Two reasons to connect pins 4, 72 and 74 anyway:
- the converter's start-up inrush and a shorted bus while transmitting both go beyond the table;
- four contacts quarter the contact resistance and keep the supply ripple of the 46 %-efficient converter off the
  shared 3.3 V.

It costs a track, so it is still recommended, but it is Low, not a fault.

**Comm WiFi, SPI pins.** The ESP-Hosted co-processor defaults for the ESP32-C2/C3/C5/C6 group are CLK 6, MOSI 7,
MISO 2, CS 10, Handshake 3, Data Ready 4 and Reset = EN. They are the ESP32-C3's SPI2 IO_MUX pins (they bypass the GPIO
matrix), and all of them can be changed in menuconfig. On the WROOM-02:

| Slot | Signal | ESP32-C3 | WROOM-02 pin | Note |
|---|---|---|---|---|
| 8 | SCLK | IO6 | 5 | IO_MUX FSPICLK |
| 12 | MOSI | IO7 | 6 | IO_MUX FSPID |
| 14 | MISO | IO2 | 16 | IO_MUX FSPIQ; strapping pin, through a buffer (below) |
| CS via 74LVC1G332 | CS | IO10 | 10 | IO_MUX FSPICS0; 10 kΩ pull-up (Espressif asks for an external pull on CS) |
| 48 ~INT | Handshake | IO3 | 15 | default pin |
| 47 CTRL | Data Ready | IO9 | 8 | set in menuconfig (default IO4), shares the boot strap as described above |
| 36 ~RESET | Reset | EN | 2 | as now |
| — | strap | IO8 | 7 | 10 kΩ pull-up (still open) |

**IO2 strap and MISO (corrected the same day).** For the strap, a **10 kΩ pull-up from IO2 to 3.3 V is enough**.
While the ESP is in reset, IO2 is an input. The strap is latched when EN rises, which the host controls, so the
firmware only has to keep the SPI bus idle (hold the bus lock) across the reset release. The remaining case is an
ESP-internal reset that latches the straps again (brownout, RTC watchdog) during another device's transfer. It is rare,
and the host recovers from it: no handshake after reset, so pulse EN again.

A buffer is a separate question: **does the ESP32-C3 SPI slave release MISO while CS is high?** Espressif's SPI slave
documentation doesn't say. If it keeps driving MISO, it fights the carrier flash and the I/O slots on the shared bus
from the moment ESP-Hosted starts. The W5500 on Comm Ethernet releases MISO when deselected (datasheet). Options:
- measure it on the first prototype: with ESP-Hosted running and the ESP deselected, read the flash or an I/O slot;
- fit a footprint for a 74LVC1G125 (~OE from the 74LVC1G332 output) with a 0 Ω bypass across it, and populate
  whichever the measurement calls for.

SPI has no formal standard: releasing MISO when deselected is the convention, not a rule. Dedicated slave chips follow
it, but there are known exceptions: SD cards in SPI mode, and MCU slaves whose MISO is a plain GPIO output. The
ESP32-C3 TRM (GPIO matrix, table 5.11-1) gives FSPIQ an output enable driven by the SPI peripheral (`FSPIQ_oe`), not a
fixed one. That points to MISO being released when the ESP is deselected, though the TRM doesn't state its slave-mode
behaviour. **Conclusion: no buffer, only the 10 kΩ pull-up on IO2, and verify on the prototype.**

Zephyr's driver (`espressif,esp-hosted`) speaks the ESP-Hosted-FG protocol, Arduino's port, with the same three GPIOs.
The co-processor firmware must be the matching ESP-Hosted-FG build, configured with the pins above.

## Comm WiFi re-check and the new Comm slot pinout, 2026-12-10

**New pinout.** `cmlib` commit `2f58077` ("Changes to the Comm slot/board connector") changes both Comm symbols.
- **~SPICS2** moves from pin 61 to pin **32**.
- **Pins 59/61** become UART_TX/UART_RX.
- **Pins 62-70** become TP1-TP5.
- **Pin 22** becomes RESERVED.
- **USART1** pins are named from the carrier's side (40 = USART1_TXD).
- **Pin 74** is named `VBAT` on both symbols.

The Colibri 8 working tree (uncommitted, after tag `rev_C`) already follows it: X8 pin 32 = ~SPICS2, 59/61/62-70 open,
and pin 74 on +3V3. The Comm Ethernet working tree follows it too (~SPICS2 on 32; 4, 72 and 74 on +3V3). The tagged
`rev_C` carrier and `rev_B` Comm Ethernet still have ~SPICS2 on pin 61. They match each other, but a module built to the
new pinout must not go into a rev C carrier as tagged: its ~SPICS2 input on pin 32 would float.

- **Comm LoRa** still has the old symbol embedded (~SPICS2 on pin 61, USART2 on 22/32). It needs the symbol update
  from the library, and its RAK UART1 then has no slot pins: leave it unconnected, or move it to 59/61 for a test rig.
- **Comm RS485** has the old symbol too. It uses neither pin 32 nor pin 61, so only the names change.
- **Pin 74, Info:** both symbols call it `VBAT`, and the carrier and the modules tie it to +3V3. If it is ever meant to
  carry a battery voltage, every module that ties it to +3V3 would short it. Rename it to 3.3V, or keep modules off it.
- `hardware-reference.md` and the slot table below describe rev C as tagged (~SPICS2 on 61). Update them when the new
  carrier revision is released.

**Comm WiFi schematic (working tree).** ERC 0. The schematic follows the new pinout, and the PCB has not been updated
from it yet: 23 net conflicts and 1 missing footprint, as expected mid-change.

| Signal | Slot | ESP32-C3 | Status |
|---|---|---|---|
| SCLK, MOSI, MISO | 8, 12, 14 | IO6, IO7, IO2 | right (ESP-Hosted defaults) |
| CS | OR(~SPICS0 20, ~SPICS1 10, ~SPICS2 32) through U2 | IO10 | right (74LVC1G332 pins 1/3/6 in, 4 out) |
| Handshake | ~INT 48 | IO3 | right |
| Data ready + boot strap | CTRL 47, R1 10 kΩ pull-up | IO9 | right; set data ready = IO9 in the ESP-Hosted firmware |
| Reset | ~RESET 36 | EN | right |
| UART | 40 → IO20 RX, IO21 TX → 42 | | right |
| I2C | 58 SDA, 60 SCL | (EEPROM) | right |
| 3.3 V | 2, 4, 72, 74 | | all four connected |

Still open:
1. **Medium: IO2 (MISO) has no pull-up.** Add 10 kΩ to 3.3 V for the strap. No buffer is needed; check on the prototype that the ESP
   releases MISO when deselected (see "IO2 strap and MISO" above).
2. **Medium: IO8 is still floating.** Add 10 kΩ to 3.3 V. UART download mode needs IO8 high.
3. **BOM:** U2 has no footprint and no MPN/LCSC (use SOT-23-6, SN74LVC1G332DBVR, C43368, as on Comm Ethernet/LoRa).
   U1 still has no MPN/LCSC.
4. **PCB:** update it from the schematic.
5. **Design:** the WROOM-02 (PCB antenna) is unchanged. The 02U is recommended for metal cabinets.

## Full re-check, 2026-12-10 (evening)

All boards were exported again from their working trees: the five under review, RS485U, RS485I, Comm Ethernet and the
Colibri 8 carrier. The carrier and Comm Ethernet were also compared with their tags (`rev_C`, `rev_B`).

| Board | ERC | DRC | Changed since the last check | Still open |
|---|---|---|---|---|
| Colibri 8 (working tree) | 0 | 0 (6 excluded) | X8 only: new Comm pinout (~SPICS2 on 32, UART 59/61, TP1-5) | release (below) |
| Comm Ethernet (working tree) | 0 | 0 | new pinout; 3.3 V on 2/4/72/74 | release (below) |
| Comm LoRa | 0 | 0 | new pinout; RAK UART1 on 59/61; 3.3 V on 2/4/72/74 | U1 MPN/LCSC; note text |
| Comm WiFi | 0 | 0 | IO8 pull-up (R2), IO2/MISO pull-up (R3), WROOM-02U-N4 (C2926676), U2 SOT-23-6 with BOM data, PCB updated | U1 value still reads `ESP32-C3-WROOM-02`; antenna in the BOM |
| Comm RS485 | 0 | 0 | new pinout; 3.3 V on 2/4/72/74 | none |
| Relay | 0 | 0 (2 excluded) | ERC exclusions cleaned; Q1/Q2 MPN; K1 duplicate field removed | D2; slot contacts (now Medium); PCB update (2 field warnings); ratings |
| Connect | 0 | 0 (1 excluded) | nothing | UART direction; LDO |
| RS485U, RS485I | 0 | 0 (excluded only) | nothing | none |

**Release, High.** The new Comm pinout moves ~SPICS2 from pin 61 to pin 32, so old and new boards don't mix:
- A Comm Ethernet built from tag `rev_B` in the new carrier: its ~SPICS2 input (pin 61) floats, and the W5500 is never
  selected reliably.
- A new-pinout module in a carrier built from tag `rev_C`: its ~SPICS2 input (pin 32) floats.

The tags and their production files still describe the old pinout. Re-release the carrier and Comm Ethernet together
(new revision letters or moved tags, regenerated production files) before ordering either, or order both from the old
tags.

**Relay, slot contacts (raised from Low to Medium).** Each terminal still uses one slot contact (a on 65, b on 67, c on
41). The carrier joins all three contacts of each terminal (a: 35/47/65, c: 41/53/71). An M.2 contact is good for about
0.5 A, while the relay switches 1 A at 30 VDC and carries 2 A. With one contact, the module is limited to 0.5 A.
Connect 35/47/65 for a, 37/49/67 for b and 41/53/71 for c.

**Relay, ratings for the site (correction to finding 6).** The G6K's 125 VAC rating doesn't apply here. The contacts go
through a 0.5 mm pitch M.2 connector, next to 3.3 V logic, with no creepage or clearance for mains. Publish the Relay
as SELV only: **30 VDC / 1 A resistive (0.5 A until all three contacts are used), and 24 VAC**, with no mains.

**Relay, still open:** D2 is still the BAV116T-7, so replace it with the onsemi 1N4148WT (C232841). The PCB lacks the
new Q1/Q2 MPN fields, so update it from the schematic. U2's ~WC is still open (Info).

**Comm LoRa, note text.** The note still says "USART2 is not connected on carrier board". The new pinout has no USART2
on the Comm slot: RAK UART1 is now on the test-rig UART (59/61). Suggested text: "Slot USART1 (40/42) ↔ RAK3172 UART2
(PA2/PA3): AT commands and firmware update, used by Colibri Runtime. Slot UART (59/61) ↔ RAK3172 UART1 (PB6/PB7):
test rig only, not connected on Colibri 8."

**Comm WiFi:** the schematic is complete for ESP-Hosted. Two details remain:
- the value field still reads the 02 while the footprint and MPN are the 02U;
- the 02U needs an external 2.4 GHz antenna with a U.FL (IPEX MHF1) pigtail, which isn't in the BOM yet.

The carrier holds ~RESET low with R126 (10 kΩ) until the firmware releases it, so EN doesn't need its own RC.

**Connect:** unchanged since the 12-10 follow-up. Its TX (PA2) is on pin 59, against the TX of DII, DIU and RS485I.
U2 is still the AMS1117 with a 10 µF ceramic.

## Final re-check, 2026-12-10 (night)

The designer's decisions:
- **Compatibility:** all earlier boards are prototypes and obsolete, so compatibility with them doesn't matter.
- **Relay:** rated 1 A, at most 36 VDC / 24 VAC (changed later; see the next section).
- **Tags:** the 18 release tags of 2026-12-08 were removed locally and on GitHub, because changes were made before the
  order:
  - `rev_C` on colibri_8, AIC, AIV, AQV, DIO1, DIU, FET, MCU2, PID1, Pt1000, SSR and TRIAC1;
  - `rev_B` on Comm Ethernet, DII, MCU6 and RS485U;
  - `rev_A` on Pt100 and RS485I.

  Older tags (2025 and 2026-09) stay. Commit hashes cited in this document and in the 12-06 review stay valid.

All boards were exported again: the five under review, RS485U, RS485I, PID1, DII, DIU, Comm Ethernet and the carrier.
ERC is 0 on all of them, except two DIU warnings that were already excluded. DRC is 0 apart from excluded entries.

| Board | Changed | Status |
|---|---|---|
| Relay | a/b/c on all three slot contacts (35/47/65, 37/49/67, 41/53/71); D2 1N4148WT (C232841); PCB updated | U2 ~WC (below); ratings (below) |
| Comm WiFi | value `ESP32-C3-WROOM-02U-N4` | antenna in the BOM |
| Connect | C10 (100 nF) removed; C11, C12 (10 µF 0805) added on +3V3 | LDO (below) |
| DII, DIU, RS485I | slot UART swapped: module RX on pin 59, TX on pin 61 | done |
| Comm LoRa, Comm RS485, Comm Ethernet, carrier, RS485U, PID1 | nothing | LoRa: U1 MPN/LCSC, note text |

**UART direction, settled.** Every board now treats slot pin 59 (`UART_TX`) as the host's or tester's TX and pin 61 as
its RX:
- I/O modules: DII, DIU, RS485I and PID1 have their RX on 59;
- Connect has its TX on 59;
- Comm slot: Comm LoRa has RAK UART1 RX on 59.

The names are from the carrier's side, as on the new Comm symbols (40 = USART1_TXD). RS485U doesn't use 59/61.

**Relay ratings.** Omron's maximum switching capacity curve (DC resistive) is flat at 1 A up to 30 VDC, and then falls
with constant power to about 0.5 A at 60 VDC. At 36 VDC it allows about 0.8 A. "1 A, 36 VDC" is therefore slightly
outside the relay's DC curve. Publish **1 A up to 30 VDC (0.8 A at 36 VDC), 1 A at 24 VAC**, resistive load, SELV
only, or limit the DC rating to 30 V. 24 VAC at 1 A is well inside the AC curve.

**Relay, ~WC.** Tie U2's ~WC (pin 7) to GND, as on every other module. Then the EEPROM is always writable, which the
host's EEPROM service and production programming need. Left open, it depends on the input reading low, and a pin
floating next to the I2C lines is a needless risk. The alternative is ~WC to a spare PCA9536 output with a pull-up, so
that the firmware unlocks writes. That protects calibration data against a runaway host, but it adds a step to
programming that no other module has, so I don't recommend it.

**Connect, LDO.** The output now has three 10 µF 0805 ceramics, about 18-20 µF effective at 3.3 V. That meets the
AMS1117's capacitance, but not its ESR: the datasheet's 22 µF is a tantalum, and the AMS1117's stability depends on
the capacitor's ESR. More ceramic lowers the ESR further. Either check the prototype with a load step (0 → 150 mA,
look for ringing on +3V3), or use the TLV1117LV33DCYR (C15578), which is stable with ceramic and fits the same SOT-223
footprint. The swap costs nothing to make now.

**PSM712 pinout, confirmed** from the ProTek datasheet (doc 05094): "For 7V, pin 3 is positive. For 12V, pins 1 and 2
are positive". So pins 1/2 on the lines and pin 3 on ground give +12 V standoff for positive line voltages and −7 V for
negative ones, as on RS485U, RS485I and Comm RS485 now. Clamping is 30 V at 30 A (positive) and 17 V at 34 A
(negative), above the ISOW1432's −12/+15 V absolute maximum, as noted.

## Check after the last changes, 2026-12-10 10:00

The designer's decisions:
- **Relay rating:** 1 A at 30 VDC, 0.5 A at 36 VDC, 1 A at 24 VAC. This is inside the G6K's curve with margin.
- **No tantalum capacitors** in any design.
- **Antennas** aren't in the PCBA BOM, because JLCPCB can't supply them. They are supplied with the product.
- colibri_8's local branch `rev-c` was deleted. It held no commits that master lacks, and it was never on GitHub.

Relay, Comm LoRa, Comm WiFi and Connect were exported again. ERC is 0 on all four, and DRC is 0 apart from excluded
entries.

| Board | Changed | Status |
|---|---|---|
| Relay | U2 ~WC (pin 7) to GND | done |
| Comm LoRa | U1: MF RAKwireless, MPN `RAK3172-T-8-SM-I`, LCSC C19723908 | done (notes below) |
| Connect | U2 is now the TLV1117LV33DCYR (C15578) | done |
| Comm WiFi | no netlist change | done |
| cmlib | `Colibri_Comm_Slot` gained SH1/SH2 (power_in), uncommitted. The carrier ties them to GND. | done |

**Connect, TLV1117LV.** The pinout matches the old AMS1117 footprint: pin 1 GND, pin 2 and the tab +3V3, pin 3 +5V.
TI specifies the part as stable with ceramic capacitors of at least 1 µF on input and output. C4 (10 µF) is on the
input, and three 10 µF ceramics are on the output. The input comes from VBUS through D1, so it stays below the 5.5 V
recommended maximum.

**Comm LoRa, U1.**
- The -T variant has a TCXO, which keeps the frequency stable over temperature and helps long receive windows at high
  spreading factors.
- RAKwireless publishes a separate RUI3 firmware image for the -T variant. A field update must use that image.
- The schematic value `RAK3172-xx-8-SM-xI` still stands for the family. The BOM fields name the CE (EU868) part.
  The FCC part is ordered per market, as described above.
- The note is correct, but it is hard to read, because "USART1" means the slot's port while "UART2" means the RAK's.
  The wiring is: slot USART1 (40/42) ↔ RAK UART2, used for AT commands and firmware updates by the Colibri Runtime;
  slot UART (59/61) ↔ RAK UART1, test rig only. The note could say exactly that.

## UART1 end to end, MCU7 → Colibri 8 → Comm modules, 2026-12-10

Not testable on the bench (no manufactured Comm module uses the UART), so traced in the netlists: MCU7 rev A
(`dab8a61`) and working tree, Colibri 8 rev B (`78a1a61`) and working tree, Comm WiFi/RS485/LoRa working trees.

| Signal | MCU7 | MCU X1 | Carrier X0 → X8 (rev B and rev C) | Comm slot pin |
|--------|------|--------|-----------------------------------|---------------|
| MCU transmits | GPIO20 = UART1 TX | 42 | X0.42 → X8.40 | 40 |
| MCU receives | GPIO21 = UART1 RX | 40 | X0.40 ← X8.42 | 42 |

The carrier crosses the pair, and does so identically on rev B and rev C. Only the X8 symbol's pin names differ (rev B
names them from the module's side, rev C from the carrier's). So slot pin 40 is always the host's TX and 42 its RX.

- **Comm RS485:** 40 → ISOW14x2 D, R → 42. Correct.
- **Comm LoRa:** 40 → RAK3172 UART2 RX (PA3), UART2 TX (PA2) → 42. Correct.
- **Comm WiFi: High, reversed (regression).** 40 (net `USART1_Tx`) → ESP32-C3 IO21 = **TXD**, and 42 (`USART1_Rx`) →
  IO20 = **RXD**: TX meets TX and RX meets RX. In the last commit (`8a3b95e`), 40 was on `USART1_Rx` → IO20, which is
  right (item 3 of "Comm WiFi rev A" below). The new Comm slot symbol (`cmlib` `2f58077`, which renames 40/42 to the
  carrier's view) put the existing wires on the other pin. Fix: slot pin 40 → IO20/RXD, IO21/TXD → slot pin 42. The
  same update fixed the I2C swap (item 1): 58 is now SDA.
  **Fixed 2026-12-10 13:46** (working tree after `5b72555`): slot pin 40 → IO20/RXD, IO21/TXD → slot pin 42. ERC 0,
  DRC 0 with schematic parity, no unconnected pads. Re-checked with it: SPI on IO6/IO7/IO2 with CS on IO10 from
  OR(~SPICS0, ~SPICS1, ~SPICS2), handshake IO3 on ~INT, data ready and boot strap IO9 on CTRL (R1 10 k), EN on
  ~RESET, pull-ups on IO8 (R2) and IO2 (R3), EEPROM at 0x50 with I2C right (58 = SDA), 3.3 V on 2/4/72/74. No open
  findings on Comm WiFi.

## Colibri MCU7 rev B (working tree, 2026-12-10 13:20)

Working tree on top of `a0fd6bd`, compared with rev A as built (`dab8a61`) and with Raspberry Pi's
"Hardware design with RP2350" (RP-008280-DS-2) and its minimal design (`RPI-RP2350A-MINIMAL_R4-S1`). Rev A is the
board running the firmware on the bench since 2026-12-10, so the circuit is proven except for what changed.

**ERC 0. DRC: only the four LED1 hole-clearance items** that rev A also has (reverse-mount LED, built without trouble).
No unconnected pads: VREG_FB is connected again.

Changes from rev A:

| Change | Verdict |
|--------|---------|
| USB_DP/USB_DM swapped back (pad 52 → `/USBM+`) | correct, fixes the rev A fault |
| R4 = 33 Ω (C23140) | correct: "an RC filter of 33 Ω and 4.7 μF is adequate" |
| R1 (10 k QSPI_SS pull-up) removed | fine: DNF in the minimal design with the same W25Q128JVS, "with this particular flash device, the external pull-up is unnecessary". R9 (1 k to Q1) stays, as required. |
| X1 pin 74 (VBAT) on +3V3 | safe: Colibri 8 rev B and rev C tie X0 pin 74 to +3V3. 3.3 V now on pins 72 and 74 (2 and 4 still open). |
| R2/R3 = 22 Ω (C23345) | wrong value, finding 2 |
| L1 = JIERR PCT201612-3R3-M (C55544566) | finding 1, **resolved 13:40**: back to the Abracon AOTA (C42411119) |

1. **High, resolved:** L1 must be the Abracon AOTA-B201610S3R3-101-T (C42411119), as on rev A. The designer changed
   it back on 2026-12-10 (ERC 0, DRC unchanged). Raspberry Pi found that the
   regulator only behaves "if the inductor is 'the right way round'": a wrong-way field "interferes with the regulator
   output capacitor … which in turn upsets the control circuitry within RP2350". Small inductors have their orientation
   "randomly distributed along a reel", which is why Abracon makes this part with a polarity dot and all parts aligned
   on the reel; other parts are "at your own risk". The LCSC listing of the JIERR part (3.3 µH ±20 %, 165 mΩ,
   2.4 A, 2.7 A Isat) states no polarity marking, so its orientation would be random from board to board. The failure
   is poor regulation under load and transients, not a dead board, so it would pass a blinky test.
2. **Info: R2/R3 are 22 Ω; Raspberry Pi specifies 27 Ω** "placed close to the chip, in order to meet the USB
   impedance specification". Accepted as is (designer's decision, 2026-12-10): the source impedance moves by about
   5 Ω of roughly 45 Ω (about 5 % reflection), which does not matter at 12 Mbit/s over a few centimetres. What matters
   is that the RP2350 has no internal series termination (unlike the STM32 USB PHYs, which need none), so R2/R3 must
   not be 0 Ω as on rev A. They sit at the connector end, about 25 mm of trace from pads 51/52.
3. **Withdrawn: L1 footprint.** `cmlib:L_0806` (two 1.0 × 1.6 mm pads, 1.0 mm apart) is exactly the recommended land
   pattern in Abracon's datasheet (rev A, 2024-09-13). The minimal design uses a tighter 0.7 × 1.7 mm at 1.4 mm pitch;
   both fit the 2.0 × 1.6 mm part.

**L1 orientation: matches Raspberry Pi.** Compared in a frame fixed to the RP2350 and seen from the component side
(MCU7 has U2, L1 and C4 on B.Cu; the two boards then differ by a 180° rotation, which keeps the winding sense):
L1 lies parallel to the chip edge with pins 46-50, pad 1 (+1V1) toward pin 50 and the LX end outward, the silkscreen
dot at pad 1 on the chip side (in Abracon's polarity drawing the dot is the "+" end; both boards put it on +1V1), and the output capacitor (C4, minimal design C7) between chip and inductor with its
+1V1 end toward pin 50. So an AOTA fitted dot to dot points its field as Raspberry Pi intends. L1 is 5.3 mm from the
chip edge against 3.75 mm in the minimal design, as on rev A.

**Checked and correct:** power pins and capacitors as in the minimal design (4.7 µF on VREG_VIN 2.0 mm from the pin,
on +1V1 and on VREG_AVDD); a 100 nF within 1.5-2.5 mm of each DVDD pin and of IOVDD 1/11/20/30/38, and at the flash;
ABM8-272-T3 with 15 pF and 1 k; RUN with 100 nF; BOOT0 → Q1 → 1 k → QSPI_SS with 10 k on BOOT0; the GPIO map,
unchanged from rev A and verified on the bench; USB now on In1.Cu, 0.2 mm, 25 mm (rev A 31 mm).

Rev B is ready to order.

## Production files before the JLCPCB order, 2026-12-10 (afternoon)

All 24 products of the December order (`business/procurement/cm-specification-2026-dec.csv`) were checked from
their committed production files: Colibri 8, MCU2, MCU6, MCU7, AIC, AIV, AQV, DII, DIO1, DIU, FET, PID1, Pt100,
Pt1000, Relay, RS485I, RS485U, SSR, TRIAC1, Connect and the four Comm modules.

**Method.** For each product:
- git: the working tree is clean, and HEAD, `origin/master` and the `rev_X` tag on GitHub are the same commit;
- Gerbers and drill files were exported again with the options of `kicad-tools/create-prod-files.sh`
  (`--use-drill-file-origin --no-protel-ext`, `--drill-origin plot`) and compared with the committed zip;
- schematic parity (DRC `--schematic-parity`), which the script doesn't run;
- the Gerber zip has every copper layer, both masks, both silks, Edge.Cuts and the drill file;
- BOM against the placement file: every BOM designator is placed, the quantities match, no duplicates, every LCSC
  number is a valid `C…`; parts missing from the BOM are only solder jumpers, logos, DIN-rail adapters, net ties,
  standoffs and Connect's DNP R6/J3;
- the QR-mark text names the right product.

ERC and DRC entries marked as excluded were not counted.

**Found and fixed by the designer:**

| Product | Finding | Fix |
|---|---|---|
| Comm LoRa, Comm RS485, Comm WiFi | **High:** board 1.6 mm thick. The `M.2-KEY-E-22x42mm` edge needs 0.8 mm, as on every other module (Comm Ethernet went from 1.6 to 0.8 mm at rev B). | stackup 0.8 mm |
| Comm WiFi | BOM line AE1 (antenna) with no LCSC number and no placement | AE1 removed (antennas ship with the product) |
| DIO1 | BOM line J1 (its own M.2 edge) with no LCSC number | J1 excluded from BOM and placement |
| Relay | silkscreen `${FAMILY} ${MODEL}` read "Colibri Fallback": `MODEL` in the `.kicad_pro` was still `Fallback` | `MODEL` = Relay |
| all four Comm modules | no revision on the silkscreen (`${FAMILY}\n${MODEL}` only), and the page settings had no revision | revision on the silk and in the page settings |

The six changed products were regenerated with the script, committed and tagged. Four existing tags were moved
(force-pushed):

| Product | Tag | Commit |
|---|---|---|
| Comm Ethernet | `rev_B` (moved) | `a30d268` |
| Comm LoRa | `rev_A` (moved) | `341fd7d` |
| Comm RS485 | `rev_A` (moved) | `37c15cf` |
| Comm WiFi | `rev_A` (new) | `ab89a38` |
| DIO1 | `rev_C` (new) | `5222187` |
| Relay | `rev_A` (moved) | `5a05ad5` |

After that all 24 passed every check above, and all four Comm production specs say 0.8 mm.

**Info, for the order:**
- *Thickness in the JLC form:* Colibri 8's prodspec says 1.5584 mm (order 1.6 mm), and TRIAC1's says 0.799999 mm
  (order 0.8 mm).
- *Parts on both sides:* Comm Ethernet (RJ45), Comm LoRa (RAK3172), Comm RS485 (U12, J1), Comm WiFi (ESP32),
  Relay (K1), RS485I (U1, D1).
- *Through-hole parts in the BOM:* Colibri 8 (Phoenix terminals, fuse holder) and Connect (USB-C).
- *Minimum hole:* 0.2 mm on Comm WiFi and DIO1, 0.4 mm on Pt100, 0.3 mm on the rest.
- *The same part under different LCSC numbers* (only matters for stock):

  | Part | LCSC numbers |
  |---|---|
  | W25Q128JVS | Colibri 8 C113767; MCUs C97521 |
  | LM358 | AIV C5423; AQV, PID1 C7950 |
  | SMAJ26A | AIV C2848697; AQV, PID1 C148225 |
  | 10 kΩ 0603 | DIO1 C98220; others C25804 |
  | 10 µF 1206 | Colibri 8 C13585; DIO1 C89632 |
  | 100 nF 0402 | Comm Ethernet C307331; MCU6, MCU7 C1525 |

- Not checked: LCSC stock and the CPL rotations (JLC's order flow shows both).

**Comm LoRa, U1 variant (Design, correction to item 3 under "Comm LoRa rev A").** The BOM has the
RAK3172-T-**8**-SM-I. RAKwireless' datasheet ordering table assigns the `-8-` SKUs to "8XX MHz for
RU864/IN865/EU868" and the `-9-` SKUs to "9XX MHz for US915/AU915/KR920/AS923". The statement that the two are the
same hardware comes from a RAK staff post on the forum (January 2023: "Otherwise they are identical", the difference
being the CE/UKCA or FCC/IC label), not from the datasheet. So a `-8` part set to AS923 with `AT+BAND` will most likely
work, but it is outside the documented ordering and outside its certification for that band. For boards meant for
AS923 (Indonesia and most of Southeast Asia) or US915, order the RAK3172-T-9-SM-I (SKU 306052).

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
- ESP-Hosted (esp-hosted-mcu), Getting Started: MCU, SPI full-duplex pin tables:
  <https://github.com/espressif/esp-hosted-mcu/blob/main/docs/getting-started-mcu.md>
- TI TLV1117LV datasheet; LCSC C15578 (TLV1117LV33DCYR), C232841 (onsemi 1N4148WT).
- ProTek PSM712 datasheet (revisions disagree on clamping figures; use the current one from protekdevices.com).
- Omron G6K datasheet: <https://omronfs.omron.com/en_US/ecb/products/pdf/en-g6k.pdf>
- TI ISOW1432 datasheet: <https://www.ti.com/lit/ds/symlink/isow1432.pdf>
- Raspberry Pi, "Hardware design with RP2350" (RP-008280-DS-2), and the RP2350A minimal design KiCad files
  (<https://datasheets.raspberrypi.com/rp2350/Minimal-KiCAD.zip>, `RPI-RP2350A-MINIMAL_R4-S1`).
- Abracon AOTA-B201610S3R3-101-T datasheet, rev A 2024-09-13 (land pattern, polarity dot); LCSC C42411119, C55544566.
- LCSC listings: C3646935, C3646939, C47190, C526441, C1671, C43368, C19723905, C19723908.
