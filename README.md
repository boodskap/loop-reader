# 4-20 mA Loop Reader

A small solar box that you can print and build yourself. It reads **any industrial sender with a 4-20 mA output**: pressure, level, temperature, flow, humidity, weight. It turns the current into the sender's own value and warns when that goes too low or too high. It sends by LoRa to a [receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

**Who it is for:** water and wastewater works, food and drink plants, textile mills, chemical stores, cold stores, farms, building services and small factories. It suits any place that already has 4-20 mA senders, or needs one where there is no power and no cable.

> [!WARNING]
> **What it must not be used for**
> - **Protecting people or machines.** Reports take minutes and can get lost. Never use it for machine protection, an emergency stop, or in place of a certified alarm.
> - **Explosive areas.** Never fit it, its cable or its junction box where fuel, gas, solvent, sewage gas or dust could form an explosive mix. Never join it to an intrinsically safe loop: that ends the loop's certification.
> - **A loop that controls or protects something.** The current stops the moment our wire comes loose. Read such a loop with a certified splitter or isolator, fitted by the plant's own people.
> - **Mains or more than 30 V DC.** Only a loop fed by an isolated extra-low-voltage supply (SELV) of at most 30 V DC may be joined to it.

## What it does

- **Reads one loop, in two ways.** It powers a two-wire sender itself with 15 V, or listens in on a loop that has its own supply. It finds out by itself which one it is.
- **Shows real units.** You tell it what 4 mA and 20 mA stand for, for example 0 and 10 bar.
- **Warns when the value stays too low or too high** for as long as you choose.
- **Notices a cut wire, a short or a sender that reports its own fault,** and says so instead of showing a wrong value.
- **Runs on sunlight.** A small panel on top charges a 500 mAh battery inside.
- **Two ways to send.** The [LoRa Receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. You can switch later without opening the case.

```mermaid
flowchart LR
  P[4-20 mA sender] -- cable --> A[Solar case on a pole or wall]
  A -- LoRa --> R[Receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> D[Display and web page]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

## Contents

[How it fits together](#how-it-fits-together) · [How it works](#how-it-works) · [Choosing the sender](#choosing-the-sender) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Fitting it](#fitting-it) · [Setting it up](#setting-it-up) · [Check it](#check-it) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the loop reader on a pole: the solar case with its circuit board and battery, on a printed shelf that holds the cable in a gland](docs/images/cutaway.png)

![Exploded view of the loop reader with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model, with the pole and the cable shown short. They show the [circuit board](#circuit-board); a hand-wired unit has the two radio boards stacked and loose parts instead. Small details on the bought parts are simplified, and yours may look different.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

## How it works

A 4-20 mA sender lets through a current that stands for its reading: 4 mA at the bottom of its range and 20 mA at the top. A current does not weaken along a long cable, and a cut wire gives 0 mA, which cannot be mistaken for a reading.

The current passes through a 100 Ω resistor in our case, and the XIAO reads the voltage across it: 0.4 to 2 V. Every look goes like this:

1. **It listens first, with its own 15 V off.** If at least 0.5 mA flows, the loop has a supply of its own. Reading it costs next to nothing, so it looks again every minute.
2. **If nothing flows, it powers the loop itself.** A step-up board makes 15 V from the battery. The program waits for the sender's warm-up time and until the current holds still, at most 2 seconds more, and switches it off again. It looks again after 5 minutes, or later for a slow sender.
3. **It judges the current.** From 3.8 to 20.5 mA is the normal range of senders after the NAMUR NE 43 recommendation. At 3.6 mA and below or 21 mA and above it is no reading. After two such looks in a row it reports a fault.

### The shared ground, and why USB stays off

The passive input is **not isolated**: its COM terminal is joined to the ground of our circuit. That works because the whole unit floats. It has its own battery and panel in a plastic case, and is joined to nothing else, so no current can flow anywhere but round the loop.

**That ends when you plug in USB.** A computer joins our ground to the mains earth, and through it perhaps to the loop, which can upset the plant's reading or damage something. So always take the loop off before you connect USB. For the same reason, one unit reads one loop only.

## Choosing the sender

**Powered from here (terminals + and −).** Choose a sender with **two wires, 4 to 20 mA, and a supply range that starts at 12 V or below**. At 20 mA about 12 V are left for it. A sender that needs 18 or 24 V will not work this way.

| Sender | Fits? |
|---|---|
| Two-wire pressure, level or temperature sender, ready within a few seconds | Yes, this is what it is made for |
| Two-wire sender that needs 10 to 60 seconds to settle | Yes, but it is read less often: see `warm_up_s` |
| Three-wire or four-wire sender | Only with its own supply, on IN and COM |
| Sender that must stay powered: gas detector, most flow meters, anything with a heater | Only with its own supply, on IN and COM |
| Sender in an explosive area, or on an intrinsically safe loop | **No** |

**A loop with its own supply (terminals IN and COM).** Our unit takes about 3.3 V from the loop at 20 mA. Allow 4 V. In a 24 V loop, add up what the sender needs, what the controller's input takes (often 5 V) and our 4 V: the sum must stay below the supply's voltage. The loop needs a sender or a source that sets its current. **Never put a supply straight across IN and COM.** We calculate about 1.4 A for a moment until the resettable fuse trips, which has not been tried.

**Equipment that is not yours:** ask its owner first, and let their electrician open the loop.

## Parts and cost

Without the sender it costs about **₹2,800**. Prices are before delivery, seen in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **2,160** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 1 | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| MT3608 step-up board, adjustable ([Robocraze](https://robocraze.com/products/mt3608-dc-dc-boost-module-2v-24v)) | 1 | 35 |
| SS8550 transistor, the 25 V 1.5 A kind ([Quartz Components](https://quartzcomponents.com/collections/newest-products/products/ss8550-pnp-transistor-1-5a)) | 1 | 3 |
| BC547 transistor | 1 | 2 (est.) |
| Resettable fuse, 50 mA, 60 V, such as RXEF005 | 3 | 90 (est.) |
| P6KE18A surge diode, one-way | 2 | 10 |
| P6KE10A surge diode, one-way | 1 | 5 (est.) |
| 1N4148 diode | 1 | 2 (est.) |
| Resistors 100 Ω 1%, 470 Ω, 10 kΩ (2), 47 kΩ, 100 kΩ; capacitor 100 nF | | 15 (est.) |
| Screw terminal, 4 ways, 3.5 mm apart, such as Phoenix PT 1,5/4-3,5-H (1984633). We saw no Indian price | 1 | 25 (est.) |
| **Cable and fixing** | | **250** |
| PG9 nylon cable gland with its nut, for 4 to 8 mm ([Flyrobo](https://www.flyrobo.in/pg9-waterproof-ip68-nylon-plastic-cable-gland-connector)) | 1 | 14 |
| Outdoor cable, 4 × 0.5 mm², round, 5 to 8 mm thick | 1 m | 40 (est.) |
| Junction box, IP65, with two glands and a 4-way terminal | 1 | 150 (est.) |
| Two outdoor cable ties up to 7.5 mm wide, or four 4 × 40 mm pan head screws with wall plugs | | 46 (est.) |
| **Printing and assembly** | | **400 (est.)** |
| ASA filament, about 160 g; small screws as below; neutral-cure silicone, foam tape and soft foam that do not conduct, insulating tape, thin wire, heat-shrink | | 400 |
| **The sender** | 1 | Not included |

**Screws**, all stainless steel:

| Screw | Qty | For |
|---|---|---|
| **M2.5 × 14 mm** pan head | 3 | Tray to base. Do not use 10 mm here: they barely grip, and the boards could shift onto the battery |
| M2.5 × 10 mm pan head | 4 | Hood |
| M2.5 × 12 mm countersunk, with plain nuts | 4 | Sunshade to hood |
| M2.5 × 14 mm pan head | 4 | Shelf to base, from below. Longer ones can come through beside the battery |

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. [The 3MF file](hardware/printed_parts_plates.3mf) holds everything, with the settings below. [The STEP file](hardware/loop_reader.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

| File | Copies | Walls, infill | |
|---|---|---|---|
| `shelf_mount` | 1 | **6, 50%** | Carries the case and holds the cable's gland. For an upright pole of 15 to 34 mm, or a wall. Prints upside down. The pressure sensor's shelf looks the same but has no hole for the gland |
| `base`, `sunshade` | 1 each | 4, 30% | The solar case, shared with other sensors. This base has an 8.5 mm cable hole, so do not take one from another sensor |
| `hood` | 1 | 4, 20% | |
| `tray` | 1 | 3, 40% | |
| `spacer_print_4` | 4 | solid | |
| `wire_sleeve` | 1 | solid | |

Use a 0.4 mm nozzle, 0.2 mm layers and ASA, which stands the sun. Do not print the shelf with fewer walls or less infill, and do not use one whose layers come apart.

## Wiring

There are two ways to build it: wire it by hand as shown here, or use the [circuit board](#circuit-board). The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

### First cut the D0 pin

Do this **before you join the XIAO and the radio board**. By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. They would spoil the reading.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead.
2. Solder the battery socket's lead to the BAT pads under the XIAO, because the radio board will cover them. Solder a wire to D0 on the XIAO itself.
3. Join the two boards. With no battery, no USB and nothing else on the D0 wire, measure between D0 and 3V3. **The meter must not show about 10 kΩ.** If it does, the pin still touches.

If the pin is not cut, the sensor should report `sensor_fault` and no value. We checked that by calculation only.

### Connections

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end |
| Heat switch, second leg | 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end | GND |
| Panel − | GND |
| Battery +, through the plug | XIAO BAT+ pad, and SS8550 emitter (E) |
| Battery −, through the plug | XIAO BAT− pad |
| 10 kΩ | Between SS8550 base (B) and emitter |
| SS8550 base | 470 Ω, then BC547 collector (C) |
| SS8550 collector (C) | Step-up board VIN+ |
| D6 | 10 kΩ, then BC547 base (B) |
| 100 kΩ | Between BC547 base and GND |
| BC547 emitter (E) | GND |
| Step-up board VIN− and VOUT− | GND |
| Step-up board VOUT+ | First resettable fuse, then terminal **+** |
| P6KE18A, striped end | Terminal **+**, after the fuse |
| P6KE18A, plain end | GND |
| Terminal **−** | Second resettable fuse, then the "signal" point |
| Signal point | 100 Ω, then GND |
| Signal point | 47 kΩ, then the wire on D0 |
| Second P6KE18A, striped end | Signal point |
| Second P6KE18A, plain end | GND |
| 100 nF | Between D0 and GND |
| Terminal **IN** | Third resettable fuse |
| Third fuse, other end | P6KE10A striped end, and 1N4148 plain end |
| P6KE10A, plain end | GND |
| 1N4148, striped end | Signal point |
| Terminal **COM** | GND |

The 1N4148 keeps a loop that is joined the wrong way round out of the measuring part, and the P6KE10A limits the voltage if a sender shorts. **Do not leave out a fuse:** a 24 V supply on **−** would put almost 6 W into the small 100 Ω resistor, right above the battery.

> [!CAUTION]
> **Take the switched supply from the battery's + and never from 3V3.** And **never let the 15 V or the loop touch D0, 3V3 or the battery**: it can destroy the XIAO and set a lithium cell on fire. Cover every joint with heat-shrink. Transistor legs differ between makers, so go by your parts' own sheets.

The radio board uses D1 to D5 and D8 to D10, so leave those free.

## Circuit board

The pictures of the board are [further up, beside the other pictures of the product](#how-it-fits-together).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it. This is version 0.1.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/loop_reader_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What is different from the hand wiring**

- The step-up converter is on the board, and two resistors set it to 15 V. There is no screw to turn.
- The D0 pin does not have to be cut, because D0 is not joined to the LoRa board here.
- A transistor (AO3401A) is meant to keep a reversed battery away from the XIAO. Still check the polarity with a meter.
- The surge diodes are two SMAJ16A (D4, D5) and an SMBJ8.5A (D6), and the 1N4148 is its flat version (D7). They are meant for static and distant lightning, not for a direct or near strike.
- The battery, panel and heat switch have plugs of their own size or number of pins.

**Files**, all in [`hardware/pcb`](hardware/pcb):

| File | For |
|---|---|
| `loop_reader.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Editing in KiCad 9 |
| [`fabrication/loop_reader_gerbers.zip`](hardware/pcb/fabrication/loop_reader_gerbers.zip) | The board maker |
| [`loop_reader_parts_list.csv`](hardware/pcb/fabrication/loop_reader_parts_list.csv), [`loop_reader_placement.csv`](hardware/pcb/fabrication/loop_reader_placement.csv) | Assembly. Whoever orders fills in the shop's part numbers and looks at each part's direction in the maker's preview |
| [`loop_reader_schematic.pdf`](hardware/pcb/fabrication/loop_reader_schematic.pdf), [`loop_reader_assembly_drawing.pdf`](hardware/pcb/fabrication/loop_reader_assembly_drawing.pdf) | Reviewing and building |
| `loop_reader.step` | The board in 3D |
| `board.py`, `fit.json` | How the board was made and checked against the case |

**To order:** 2 layers, 1.6 mm thick, lead-free finish. The maker can fit the small parts. The plugs and the two radio boards are soldered by hand.

**Plugs:**

| Plug | Type | For |
|---|---|---|
| J1 BATTERY | JST PH, 2 pins | The battery. Its + and − are printed beside it |
| J2 SOLAR | JST XH, 2 pins | The panel |
| J3 HEAT SW | JST XH, 3 pins | The heat switch, on the two outer pins |
| J4 LOOP | Screw terminal, 4 ways | From left to right as printed: **COM, IN, −, +** |

**Putting it together**

1. Solder the small parts, or have the board maker do it, then the four sockets.
2. **Measure the 15 V before the radio boards go on.** Feed the battery socket from a bench supply at 3.7 V, limited to 0.3 A, plus to +. Join the hole of the XIAO's D6 pin to the supply's + for a moment. Between J4's **+** and **COM** there should be 14.4 to 15.6 V. Take the wire away, and it should fall towards 0 V. If it does not, stop and look for the fault. Then take the supply off.
3. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them to 2 mm or less.
4. Solder two 1 × 7 pin rows for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
5. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
6. Power it by USB first, without the battery, and load the program. Then unplug the USB, check the battery's polarity with a meter, and plug the battery in.

**In the case:** use no screws for the board, because the battery is right below. The tray's cable tie slots cannot hold it either: use tape and a foam pad.

1. **Cut every pin under the board to 2 mm or less, and the four of the screw terminal too.** Uncut, its pins reach 2.9 mm and press on the tray. Put insulating tape over the heads of the tray's three steel screws. Two of them lie right under the board, and a long pin that touches one could cause a short.
2. Lay the board on the tray on 2.5 mm thick foam tape that does not conduct. The wires come up through the opening in the corner that the board leaves free.
3. Stick a pad of soft foam that does not conduct, about 10 × 12 mm and 7 mm thick, on the flat top of the LoRa board. It goes between the two rows of pin tips, at the end away from the button. In our 3D model the gap from there to the hood's roof is 5.7 mm. Measure yours, and take foam that is 1 to 1.5 mm thicker than your gap.
4. Close the hood. It should touch the pad lightly and so keep the board down. If you have to press the hood to close it, the pad is too thick.

In [Assembly](#assembly), leave out steps 1 to 3.

**Not confirmed from a maker's drawing:** the height of the LoRa board's sockets (we took 8.5 mm), the thickness of both radio boards (1.2 mm), the pins of the fuses (5.1 mm apart), the size of the screw terminal if yours is another make, and the order of the SS8550's legs (1 B, 2 E, 3 C). Compare them with your parts before you order.

## Loading the firmware

**Take the loop off first.** The program loads from the Arduino IDE over USB-C. **On a hand-wired unit, cut the [D0 pin](#first-cut-the-d0-pin) before you join the boards. Always fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/loop_reader`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Assembly

On a hand-wired unit, first [cut the D0 pin](#first-cut-the-d0-pin). Load the firmware. **Do all of this on a table, with no loop connected.** Finish all soldering before the battery goes into the case. If the battery's plug is the wrong way round for yours, change it **one wire at a time**, so that the two bare ends can never touch.

**The step-up board (hand wiring only)**

1. Solder the transistors, resistors, fuses and diodes, and cover each joint with heat-shrink. **Do not join any of it to the XIAO or the battery's wires yet.**
2. **Set it to 15 V. It is not sold set to that.** Feed the switched side from a bench supply at 3.7 V, limited to 0.3 A: + to the SS8550's emitter, − to GND. Touch the loose end of the 10 kΩ resistor for D6 to the supply's +. Measure between VOUT+ and VOUT−, and turn the small screw until it shows **15.0 V**. It can take many turns. When you take the resistor away, the output should fall towards 0 V.
3. Put a drop of nail varnish on the screw. Then join the circuit to the XIAO and the battery socket's wires, and the resistor to D6.

**The cable, shelf and case**

4. Put the gland through the shelf from below, with its nut in the pocket on top, and tighten it. Screw the shelf to the base from below with four **M2.5 × 14 mm** screws, snug and no further.
5. Take the outer jacket off the last 120 mm of the 1 m cable. Push it up through the gland until the jacket ends just above the nut, and lead **only the four thin wires** through the base and up through the tray's corner opening. Tighten the gland's cap, and pull on the cable by hand: it must not slip.
6. Tape the battery to the base with the heat switch touching it. Screw the tray over them with **three M2.5 × 14 mm** screws. No wire may be pinched, or lie across the battery.
7. Join the wires to the terminal, and write down which colour goes to **+**, **−**, **IN** and **COM**. Put a ferrule on each wire, or twist it tight, so that no loose strand can touch the next one.
8. Lay the circuit board on the tray [as described above](#circuit-board). For a hand-wired unit, lay the radio stack and the step-up board side by side on 2.5 mm foam tape that does not conduct, and stick a pad of soft foam on each, 1 to 1.5 mm thicker than the gap to the hood's roof and clear of the sunshade's nuts. Do not put cable ties round the tray.
9. Stick the LoRa antenna flat inside the hood's long wall.
10. Screw the sunshade to the hood through the four spacers with the M2.5 × 12 mm screws and nuts. Bond in the panel, and seal its edge, the wire sleeve, the screws and the cable's hole in the base with neutral-cure silicone. Let it dry for a day.
11. Check the battery's + and − with a meter, plug it in, and close the hood with four M2.5 × 10 mm screws.
12. **Mark the loose end of the cable** with the four names, and cover each bare end with tape on its own.
13. [Set it up](#setting-it-up) and [check it](#check-it) now, before it goes outside.

## Fitting it

**The case stays closed on site.** Its cable ends in a junction box, and the sender's cable goes to the same box.

1. Choose a place where the sun reaches the panel, out of people's way and away from vehicles. On a ladder, work with two people. Do not work in a thunderstorm.
2. Strap the shelf to an upright pole of 15 to 34 mm with two outdoor cable ties, or put four 4 mm **pan head** screws with wall plugs into a wall. Countersunk heads can split the print. Do not hang it where it could fall on somebody. Never drill where cables or pipes may be hidden.
3. Fix the junction box below it. Let both cables hang in a loop below their glands, so that rain drips off.
4. Connect **either A or B, never both**, and tape over the ends of the two wires that you do not use.

| | A: we power the sender | B: the loop has its own supply |
|---|---|---|
| **Before you start** | Nothing to switch off | **An electrician switches the loop's supply off**, and tells whoever watches that value |
| **+** | Sender's + | Not used |
| **−** | Sender's − | Not used |
| **IN** | Not used | The wire that the current comes from, for example the sender's − |
| **COM** | Not used | The wire that leads back, for example to the controller's input or the supply's − |

5. For B, first check with a meter that the supply is DC and gives no more than 30 V. Then open the loop at one point and put our IN and COM into the gap. If it reads nothing, IN and COM are the wrong way round: switch off and swap them.
6. **Work inside an electrical cabinet is for an electrician,** with the cabinet switched off. Keep our wires away from mains wires. Our case and junction box stay outside the cabinet.
7. If the sender's cable has a screen, earth it at one end only, at the cabinet. Do not join it to our unit.
8. Keep the sender's cable to about 30 m. Longer ones pick up more from lightning far away.

A pressure or level sender goes into a pipe or tank by its own rules. Let a plumber or the plant's fitter do that, with the pressure off.

**To take it out again** from a loop with its own supply: switch the supply off first and join the two loose loop wires, or the loop stays open.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) with its **current firmware**: versions from before 26 December 2026 do not know this product. The reader gets its own card on the receiver's web page.
2. Open the card's settings, give it a name, and set these. **The four values are in hundredths**, so write 1000 for 10.

| Setting | At first | What it does |
|---|---|---|
| `value_at_4ma` | 0 | What 4 mA stand for, in hundredths of the sender's unit |
| `value_at_20ma` | 10000 | What 20 mA stand for. The first setting shows 0 to 100 percent |
| `low_value` | 0 | Warn below this value |
| `high_value` | 0 | Warn above this value. **While the low one is not smaller than the high one, there are no warnings** |
| `alarm_delay_min` | 10 | How many minutes it has to stay outside |
| `warm_up_s` | 1 | Seconds that the sender needs after it gets power, 1 to 60. See its data sheet |
| `scale_per_mille` | 1000 | Corrects the measured current. See [Check it](#check-it) |
| `period_s` | 900 | Seconds between reports. Warnings come sooner |

**Examples**

| Sender | `value_at_4ma` | `value_at_20ma` | Warn outside | `low_value` | `high_value` |
|---|---|---|---|---|---|
| Pressure, 0 to 10 bar | 0 | 1000 | 2 to 8 bar | 200 | 800 |
| Temperature, −50 to 150 °C | −5000 | 15000 | 2 to 8 °C | 200 | 800 |
| Level, 0 to 5 m | 0 | 500 | below 1 m | 100 | 10000 (never reached) |

A warning ends when the value is back inside by a fiftieth of the sender's range, or by a quarter of the gap between the two limits if that is less.

**A longer warm-up means fewer looks.** To spare the battery, a sender that we power is on for one hundredth of the time at most. With 10 seconds it is read about every 17 minutes, and with 60 seconds about every 1 hour 45 minutes. Reports in between repeat the last reading, and a warning can come that much later. A loop with its own supply is always read every minute.

It reports:

| Name | Meaning |
|---|---|
| `scaled_value` | The sender's value. The unit is not sent, so put it in the sensor's name, such as "Tank 3, bar" |
| `loop_current_ma` | The current itself, for finding faults |
| `alarm` | The value has stayed too low or too high |
| `sensor_fault` | No sensible current: a cut wire, a short, wires swapped, too little voltage, a fault that the sender reports, or a D0 pin that was not cut. The value is then left out |
| `temperature_c` | Inside the case |
| `battery_mv`, `charging`, `battery_low` | Its battery |

### Settings over USB

**First take the loop's wires off in the junction box.** Then connect the reader by USB and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set value_at_20ma 1000`. Close the Serial Monitor and the reader starts again with them. After 15 minutes it starts again by itself. Settings that were answered with OK are kept.

## Check it

1. **Try the numbers on the table.** Join a loop calibrator, or a 12 V sender, to the cable's end. A 1.2 kΩ resistor (half a watt) between **+** and **−** also works: it should give about 11 to 12 mA.
2. **Correct the current.** Put a multimeter on its mA range in series with the loop, and compare it with `loop_current_ma`. New `scale_per_mille` = old one × meter ÷ reading. With 12.10 mA on the meter and 12.00 reported, set 1008. The meter must be better than the error you want to remove.
3. **Try the fault.** Open the loop. After two looks, so within about ten minutes, `sensor_fault` should be yes, and `scaled_value` should be gone.
4. **Try a warning.** Set limits that the present value lies outside of, wait for the delay, and set them back.
5. **On site, compare** with a gauge or the plant's own display. For a loop with its own supply, check that the plant's display shows the same as before you came.
6. **Twice a year,** look at the ties or screws, the glands and the print. Replace a shelf that has cracked, bent or turned chalky. Compare the value again.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the sensor by USB as [above](#settings-over-usb) and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. To pass readings on to Boodskap, follow the LoRaWAN steps in your Boodskap Space.

A sensor that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

Settings can be changed with a downlink on port 1. The sensor takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"period_minutes": 30}` | `00 01 90 1C` | Minutes between reports, 1 to 720 |
| `{"value_at_4ma": -5000}` | `00 3D 8F 4E` | 4 mA stand for −50.00 |
| `{"value_at_20ma": 1000}` | `00 3E D0 0F` | 20 mA stand for 10.00 |
| `{"low_value": 200}` | `00 3F 90 03` | Warn below 2.00 |
| `{"high_value": 800}` | `00 40 C0 0C` | Warn above 8.00 |
| `{"alarm_delay_min": 20}` | `00 1A 28` | But only after 20 minutes |
| `{"warm_up_s": 10}` | `00 41 14` | The sender needs 10 seconds |
| `{"scale_per_mille": 1004}` | `00 06 D8 0F` | Corrects the current by 0.4% |
| `{"link": "receiver"}` | `02` | Go back to the receiver |

The reader keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often than you asked.

## Battery life

**These are estimates. Nothing has been measured.** They are for a 500 mAh cell **without any sun**, reporting every 15 minutes to the receiver, and assume that the [D0 pin is cut](#first-cut-the-d0-pin).

| Loop | Uses a day, about | Lasts, about |
|---|---|---|
| With its own supply | 4 to 5 mAh | 3 months |
| Powered from here, sender ready in 1 second | 7 mAh | 2 months |
| Powered from here, slow sender | 14 to 24 mAh | 3 to 5 weeks |

In direct sun the panel should refill a day's use of a quick sender within an hour, and of a slow one within a few hours. In deep shade it may not keep up, so look at `battery_mv` in the first weeks. LoRaWAN over a long distance uses more.

Below 3.55 V it reports only once an hour, but still sends warnings. Below 3.3 V it no longer reads the loop, **sends nothing and gives no warnings** until the sun has charged it. So look into it when the receiver has not heard from it for a while. To charge by USB, take the loop off and the hood off in a dry place. The heat switch stops charging by the sun above 40 °C, but not charging by USB.

If the program hangs, a watchdog in the chip restarts it within 15 minutes, which also switches the 15 V off.

## Limits and cautions

- **Not a safety device,** and not for explosive areas: see [the top of this page](#4-20-ma-loop-reader).
- **The input is not isolated.** Take the loop off before you connect USB. See [The shared ground](#the-shared-ground-and-why-usb-stays-off).
- **It can break the loop.** If our fuse trips, a wire comes loose or somebody takes the unit out, the current stops and the plant's controller sees a cut wire. While our unit is only switched off or its battery is empty, the current still flows.
- **24 V by mistake.** The resettable fuses and surge diodes are meant to survive a sender that shorts. A supply straight across IN and COM, or on **−**, makes the parts hot for some seconds until a fuse opens. That is worked out and not tested. After such a mistake, check the reader against a meter before you trust it.
- **Heat weakens the fuses' margin.** They hold 50 mA at 20 °C and less in a hot case. We could not open the maker's page for the value at 60 °C.
- **Accuracy.** Before you correct it, the current should be within about 2%. After the correction at one point we expect about 0.5% of the range at a similar temperature. We have not measured it. The sender's own error comes on top.
- **Not for billing.** It is not an approved meter.
- **Slow.** It sees one moment in every one to five minutes. Short peaks pass unseen.
- **Lightning.** The surge diodes are meant for static and distant lightning only. A strike nearby can destroy the reader and the sender.
- **Rain.** The case sheds rain but is not sealed. No test for its rating was made.
- **Strength is only simulated,** for the shelf printed in ASA at 60 °C with the settings above, and for brief loads. Our goal was an estimated margin of 2. A push or pull of 100 N (about 10 kg) at the top of the case gave 3.2 to 5.7 on a wall and 4.1 to 4.8 strapped to a pole. A sudden tug of 200 N on the cable gave **2.0, just the goal**. No print was tested, and one with badly bonded layers can break at about 60% of that. Screws, plugs, ties, the gland's grip and the case were left out. Do not lean on it or use it as a handle.
- **Battery.** Do not use a swollen, dented or unprotected cell.
- **Privacy.** Readings to the receiver are signed, so they cannot be forged without your key, but anybody in range can read them. If a plant's figures are secret, use LoRaWAN, which encrypts them.
- **Radio rules.** The link to the receiver uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the loop reader and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 240 x 225 x 135 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- The reading against a loop calibrator, from 3.5 to 21.5 mA and from −10 to 60 °C, on both inputs.
- 24 V straight across every pair of terminals, both ways round, for an hour. Then the fuses' trip time in heat and cold.
- The 15 V on a low battery, and the warm-up time of common senders.
- The shelf, printed, loaded until it breaks, and after a year in the sun. The cable's pull in a real gland.
- Rain, a hot day, radio range beside steel tanks, and battery life in shade.

**Improve**

- Isolate the input, or use a measuring chip with a lower resistor, so that USB can stay plugged in and the loop loses less voltage.
- Use a 16-bit converter and a 0.1% resistor, and calibrate each unit at the factory.
- Let the user choose 15 or 24 V for the sender, and read HART senders digitally.
- Read four loops with one unit, with every input isolated from the others.
- Put an M12 connector on the case, and mould the case with a seal (IP66 or better).
- Certify a version for explosive areas. That is a new design from the start and not an add-on.
- Make one board with its own certified radio module, in place of the carrier board and the two bought ones. Give every unit its own radio key at the factory.

**Standards and approvals to look at** (a starting point: we have not checked the design against them)

| Subject | Where to look |
|---|---|
| The current signal | IEC 60381-1, NAMUR NE 43 for fault currents |
| Safety of measuring equipment | IEC 61010-1 |
| EMC and surges | IEC 61326-1, IEC 61000-4-5, EN 301 489 |
| Explosive areas | IEC 60079 series, ATEX in Europe, PESO in India |
| Calibration | IEC 61298, an NABL laboratory in India |
| Water and dust | IEC 60529 (IP rating) |
| Radio | Equipment type approval from the WPC wing in India, EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Materials and waste | RoHS, India's e-waste and battery waste rules |
| Connected products | IEC 62443 for plants, ETSI EN 303 645, LoRaWAN certification by the LoRa Alliance |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/loop_reader`](firmware/loop_reader) | The program. `loop_reader.ino` and `loop_math.h` are about the loop. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
