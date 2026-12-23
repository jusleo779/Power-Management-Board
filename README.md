# Power Management Board

![Assembled Rev A board, top view](board-photo.jpg)

An adjustable linear bench power supply on a 2-layer PCB, designed in Altium and assembled by hand. It runs from a 30 V DC adapter, has an adjustable output with a hardware current limit, and generates its own 5 V rail for an Arduino Nano.

**Status:** Complete (Rev A). Designed, assembled and tested. The power supply section works: the output adjusts from 2.7 V to 23.8 V, and the current limit measured 0.31 to 0.32 A against a 0.32 A design value. The voltage display does not light; see [Known issues](#known-issues).

## Specifications

| Item | Design value | Measured (Rev A) |
|---|---|---|
| Input | 30 V DC, pluggable screw terminal (P1) | 29.5 V |
| Output range | 1.25 V to ~22 V, set by a 10-turn potentiometer | 2.7 V to 23.8 V |
| Current limit | 0.32 A (1.25 V across a 3.9 Ω sense resistor) | 0.31 to 0.32 A |
| Logic supply | 5 V from a RECOM R-78K5.0-2.0 switching module | about 5 V |
| Protection | Reverse-polarity diode, current limit, LM317 thermal shutdown | Current limit tested |
| Display | 3-digit 7-segment, multiplexed by an Arduino Nano | Not working |
| PCB | 2 layers, 100 × 100 mm, 1 oz copper, 44 parts (25 SMD, 19 through-hole) | |
| Design tool | Altium Designer 26 | |

## Block diagram

```mermaid
flowchart LR
    P1["P1: 30 V in"] --> D1["D1: SB160<br/>reverse-polarity"]
    D1 -->|V_PROT| U1["U1: LM317<br/>current limit"]
    U1 --> U2["U2: LM317<br/>adjustable output"]
    P3["P3: front-panel pot"] --> U2
    U2 -->|VOUT| P2["P2: output"]
    D1 -->|V_PROT| F["LC input filter"]
    F --> U3["U3: R-78K5.0<br/>5 V module"]
    U3 --> D2["D2: 1N5819"]
    D2 --> MD1["Arduino Nano"]
    U2 -->|"R3/R4 divider"| MD1
    MD1 --> P4["P4: display header"]
    MD1 --> Q["Q1-Q3: digit drivers"]
    Q --> P4
    P4 --> DS1["3-digit display<br/>(off-board)"]
```

## Schematic

![Full schematic](schematic.png)

## How it works

**Input protection.** D1, an SB160 Schottky diode, is there to block current if the adapter is connected backwards. It drops up to about 0.5 V, so the internal rail (V_PROT) sits just below the input. It measured 29.4 V with no load on the output.

**Current limit (U1).** U1 is an LM317 wired as a constant-current source. It holds 1.25 V across R1 (3.9 Ω), which caps the output at about 0.32 A, even into a short circuit.

**Voltage regulator (U2).** U2 is an LM317 in its standard adjustable circuit. A potentiometer on connector P3 sets the output voltage. C5 on the ADJ pin is a do-not-populate footprint, reserved for ripple reduction if testing calls for it.

**5 V logic supply (U3).** A RECOM switching module converts V_PROT to 5 V for the Nano. L1, L2, and ceramic capacitors form an input filter that keeps switching noise off the input rail. D2 stops USB power from feeding back into U3 when the Nano is plugged into a computer.

**Measurement and display.** R3 (43 kΩ) and R4 (10 kΩ) divide VOUT by 5.3, so the highest measured output of 23.8 V reaches the Nano's A0 pin as about 4.5 V, inside its 0 to 5 V range. C11 filters the reading. The display is off-board and connects through header P4. R5 to R12 limit the segment current, and Q1 to Q3 (2N3904) switch each digit's common pin through base resistors R13 to R15.

## Firmware

`PowerBoard_Display.ino` averages 100 readings of the output voltage, multiplexes the three digits at about 167 Hz, and prints the reading over USB serial at 115200 baud. At startup it lights every segment for 1.5 seconds as a wiring check.

The code uploads and runs on the Nano. Its voltage reading was not calibrated or compared with a meter on the finished board.

`All_On_Test.ino` turns on every segment and digit continuously. I used it to debug the display.

## Test results

![Test setup: 30 V adapter wired to P1 and the potentiometer on P3](test-setup.jpg)

Measured on December 22, 2026 with a handheld multimeter and no load on the output, except for the current-limit test.

| Test | Result | Expected | Status |
|---|---|---|---|
| Short check before power: input, V_PROT, VOUT and 5 V to GND | No shorts | No shorts | Pass |
| Input at P1 | 29.5 V | ~30 V | Pass |
| V_PROT, after D1 | 29.4 V | Just below the input | Pass |
| 5 V rail, before D2 | ~5 V | 5 V | Pass |
| Highest output | 23.8 V | ~22 V | Pass |
| Lowest output | 2.7 V | 1.25 V | Higher than designed |
| Current limit, output shorted through the meter for about 3 s | 0.31 to 0.32 A | 0.32 A | Pass |
| Nano powered from the board's 5 V rail | Runs | Runs | Pass |
| Voltage display | Does not light | Matches the meter | Not working |

**Not tested:** performance under a sustained load, output ripple, regulator temperature over time, and reverse-polarity protection.

## Known issues

**The display does not light.** What I checked:

- The part is correct: a Kingbright BC56-12GWA, common cathode.
- The voltages at the display header (P4) match what the all-on test should produce.
- Grounding the middle digit directly, which bypasses its transistor, did not light it.
- A few segments lit briefly earlier in testing, before I re-ordered the display wires.

I suspect a defective display, but I did not confirm it with a replacement. Q1 to Q3 were not proven to switch, and one of them has a broken leg, so a fault on the board side is not ruled out. To isolate it, I would test the display alone with a known supply, then swap in a new one.

**The lowest output is 2.7 V instead of 1.25 V.** By the LM317 formula, that equals about 116 Ω of resistance still in the potentiometer path. I did not confirm the cause. The first thing to check would be whether the potentiometer is at the end of its travel.

**The heatsink pins are only partly soldered.** The heatsinks absorbed heat faster than my iron and hot air station could supply it, so solder did not flow into the holes. The pins only hold the heatsinks up and are not part of the circuit, but they are a mechanical weak point. The board should be handled by its edges.

## Problems found and fixed

| Problem | Cause | Fix |
|---|---|---|
| Wrong capacitor values, found while checking parts during assembly | C9 and C12 were specified as 0.22 µF parts instead of 10 µF, and C6 as 0.47 µF instead of 22 µF | Ordered and fitted the correct values |
| Output unstable, and the knob read as an open circuit | The potentiometer wires were only taped in place, so they came loose. An open connection drives the output to its maximum. | Soldered both wires |
| No power from the DC jack | The jack and adapter plug did not make reliable contact | Removed the jack and wired the adapter's cable to the P1 plug |

## Design decisions

| Decision | Reason |
|---|---|
| 30 V input | Reaching 21 V at the output costs about 0.5 V in D1, 3.25 V in U1, and 2 V of U2 dropout. 30 V leaves a maximum near 22 V. |
| 0.3 A current limit | A lower limit keeps the heatsinks small enough for the enclosure. |
| Separate heatsink per LM317 | Worst case, U2 dissipates ~7.6 W (1.25 V out at 0.3 A) and U1 ~9 W into a shorted output. Each regulator bolts to an Ohmite RA-T2X-64E (3.1 °C/W) through an insulating pad. Each LM317 tab carries that regulator's output voltage, so the pads must keep the tabs isolated from the heatsinks. |
| Switching module for 5 V | A 7805 running from 30 V would waste about 2.5 W at 100 mA. The R-78 module needs no heatsink. |
| Off-board display on a header | The display can be placed on a front panel instead of being fixed to the board. |
| Hand assembly | Most parts are through-hole or 1206 size, and the Nano and heatsinks need hand soldering at any factory. |

## PCB layout

| Top Layer | Bottom Layer |
|---|---|
| ![PCB layout in Altium: top layer](pcb-layout-top-layer.png) | ![PCB layout in Altium: bottom layer](pcb-layout-bottom-layer.png) |

- **Layers:** GND pours on both layers, with thermal-relief connections for easier hand soldering. A few display segment traces cross to the bottom layer through vias, so the pour is broken in the lower-left area under those traces.
- **Trace widths:** 0.6 mm for a 10-net Power class (input, protected rail, both regulator outputs, the 5 V path and GND); 0.254 mm for signals.
- **Clearance:** 0.152 mm (6 mil), with margin above JLCPCB and PCBWay minimums.
- **Placement:** power path and connectors along the back edge, display and knob connector toward the front, Nano USB port left clear for programming. Electrolytic capacitors sit 10 to 15 mm from the heatsinks, since each 10 °C of extra heat roughly halves their life.
- **Mounting:** four non-plated 3.2 mm holes for M3 screws, each with a 3.5 mm keep-out ring for the screw head.

| Top (3D) | Bottom (3D) |
|---|---|
| ![3D render, top side](pcb-3d-top.png) | ![3D render, bottom side](pcb-3d-bottom.png) |

### Documented rule exceptions

- **Q1 to Q3 solder mask sliver.** The TO-92 pads sit 8.66 mil apart. With 4 mil mask expansion per side, the sliver between them is 0.66 mil, below any fab's minimum. The fab removes it, which works for hand-soldered through-hole transistors. A scoped rule covers only these three parts.
- **U1/U2 overlap MP1/MP2.** Each regulator bolts to its heatsink, so the footprints overlap by design. A scoped component-clearance rule at 0 mm still flags any 3D interference between the parts.

## Assembly notes

![3D side view showing heatsink height](pcb-3d-side.png)

- **Order:** fit C9 and C12 with hot air before the heatsinks, which would otherwise block the nozzle and draw heat away.
- **Regulators:** insert U1 and U2 without soldering, bolt each tab to its heatsink through the insulating pad and a nylon shoulder washer, then solder the legs. The screw sets the height; the regulator body ends up 2 to 4 mm above the board. Check that the middle leg has no continuity to the heatsink before soldering.
- **Screws:** use #4-40 for the regulators. M3 does not fit through the shoulder washers.
- **C1 polarity:** The silkscreen line marks the negative (GND) side, at the square pad. C6 uses a "+" mark at its square pad instead. The board uses both conventions, so check each capacitor.
- **Potentiometer:** use pins 1 and 2 and leave pin 3 empty, so turning clockwise raises the voltage.
- **Enclosure:** The heatsinks stand 63.5 mm tall. Print the box in PETG or ASA (PLA softens near 60 °C) and put vents above both heatsinks.

## What I would change in a next revision

- Mount the potentiometer on the board, or use a locking connector with strain relief.
- Use longer hand-solder footprints for the SMD parts, and an inductor for L2 with terminals that an iron can reach.
- Use one polarity marking style for every electrolytic capacitor.
- Check each part's actual value against the schematic before ordering, not only its part number.
- Give extra space between the input connector and the heatsink

## Project scope

**Completed:** requirements and block design, schematic, PCB layout, board order, hand assembly, power supply testing, and Nano firmware.

**Not completed:** working voltage display, calibration of the voltage reading, load, ripple and temperature testing, and the 3D-printed enclosure.

## Files

| File | Contents |
|---|---|
| `Power Management Board.PrjPcb` | Altium project |
| `PowerBoard.SchDoc` | Schematic |
| `PowerBoard.PcbDoc` | PCB layout |
| `PowerBoard_Display.ino` | Nano firmware: voltage measurement and display |
| `All_On_Test.ino` | Display wiring test |

## Author

Justin Leong
