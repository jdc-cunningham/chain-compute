## Notes: Phase 1, first link PCB and band hardware (written with Claude)

Goal: design and hand-assemble my first PCB, a **19 x 19 mm (0.75") compute link** with a PY32F030 on it. Phase 0 (breadboard) is in [CLAUDE_PHASE_0.md](CLAUDE_PHASE_0.md).

### Form factor: 0.75" square links (changed from 0.5")
- Link size: **19.05 x 19.05 mm (0.75") max**
- **Every link is the same size**, with the same connector pads at each end, in the same positions, so any link plugs into any other
- Breakout boards are only for the breadboard. In the band, every part is the **bare part on my own link PCB**.
- **Screen: find a smaller OLED** (decided Dec 28, 2026). 0.96" is the diagonal: the bare glass is ~26.7 x 19.3 mm and the module ~27 x 27 mm, so it doesn't fit 19 mm, or even a 1" square. Keep the 0.96" module for the breadboard.
  - Candidates: 0.66" (64x48), 0.49" (64x32), 0.42" (72x40). Check the **outline size** in the listing, not the diagonal, and that it's I2C with an SSD1306-type controller, so the current driver needs only small changes.
  - The menu needs a new layout: COMPUTE in the 16x26 font is 112 pixels wide.
  - Fallback: make every link ~28 x 20 mm (long side along the arm) and use the bare 0.96" glass.
- Bigger rigid links bend less around the wrist; 19 mm is still fine.

### What fits in one 19 mm link
| Part | Size | Fits? |
|---|---|---|
| PY32F030 QFN-32 | 5 x 5 mm | ✅ easily, but hard to hand-solder (pads underneath) |
| PY32F030 TSSOP-20 | ~6.5 x 6.4 mm with legs | ✅ **my pick** |
| PY32F030 LQFP-32 | ~9 x 9 mm with legs | ✅ now fits, with room left (and more pins) |
| TTP223 touch chip (SOT-23-6) | ~3 x 3 mm | ✅ the pad can be copper on the PCB |
| TTP223 module | 15 x 11 mm | ✅ fits, but the bare chip is neater |
| Alps SKRH 5-way switch | ~7.5 x 7.5 mm | ✅ room for the chip beside it |
| BlackBerry trackball module (bare) | roughly 10 mm square (measure) | ✅ probably with the chip on the same side; 2-sided is easier |
| BlackBerry optical trackpad sensor | roughly 10 x 10 mm (unconfirmed, measure) | ✅ plus the tiny flex connector |
| Cirque round trackpad | 23 mm minimum | ❌ |
| 0.96" OLED | ~27 mm module / ~26.7 mm glass | ❌ (see above) |
| Small LiPo (e.g. ~501515 class) | ~15 x 15 x 5 mm, roughly 40–80 mAh (check listings) | ✅ much more useful than a 0.5" cell |

### Chip package
- Buying new means I choose the package: **TSSOP-20 PY32F030F18P6TU** (LCSC C3018715, ~$0.33 each, ~1,400 in stock Dec 2026; also ~$2 for 10 on AliExpress)
  - Sibling PY32F030F28P6TU (C3018716): not sure what the 1 vs 2 changes. Check the datasheet.
  - **Check the TSSOP-20 pinout** has PA13 (SWDIO), PA14 (SWCLK) and a USART TX/RX pair on pins (some pins are shared on 20-pin packages)
  - Practise first: solder bare chips onto TSSOP20-to-DIP adapters (0.65 mm side) with 100 nF + 1–4.7 µF decoupling, then breadboard them
  - Legs 0.65 mm apart: solderable with an iron and flux, and I can inspect and fix every joint
  - ~15 GPIO: enough for the ring UART, I2C, SWD, the RGB LED and a few touch pads
- QFN-32 is possible with a hot plate + paste + stencil, but I can't see or easily fix the joints. Not for the first board.
- Boards come from **OSH Park** (my choice). They only make bare boards, with no parts or assembly, so I order the chips and passives separately (LCSC, or DigiKey/Mouser for faster US delivery) and solder them myself. Buy enough parts for several boards; the first one or two may not work.

### Compute link schematic (about 8 parts)
| Part | Why |
|---|---|
| PY32F030 (TSSOP-20) | The brain |
| 100 nF capacitor, right next to VCC | Decoupling. Always required. |
| 1–4.7 µF capacitor on VCC | Bulk storage for current spikes |
| RGB LED (~2 x 2 mm) + 3 resistors | Activity display: colour = state, on 3 PWM pins (see Phase 0 notes). ~1–2 mA per colour. |
| Pads at both ends: VBAT, GND, TX/RX, spare | Link-to-link connection |
| Pads: SWDIO, SWCLK, NRST, VCC, GND | Programming, with soldered wires or pogo pins |
- **No crystal:** the internal 24 MHz oscillator (up to 48 MHz) is accurate enough for 1 Mbaud UART
- **No regulator:** the chip runs straight from a 3.0–4.2 V lithium cell (1.7–5.5 V range)
- Use **0603** passives (0402 is painful by hand)
- The datasheet's "typical application" section shows where the capacitors go

### The board
- **Fab: OSH Park**, 2 layers, 19 x 19 mm = 0.5625 sq in. Prices are per square inch, per set of 3 copies:
  | Service | Price | 0.75" link (3 copies) | Turnaround |
  |---|---|---|---|
  | 2-layer prototype | $5 / sq in | ~$2.81 | ~12 days (check their shipping page) |
  | 2-layer **Super Swift** | $10 / sq in | ~$5.63 | ships within 5 business days (order before 11 AM Monday → ships by Friday). 1.6 mm thick only. |
  | 2-layer 2oz 0.8 mm | see their site | | thinner board, slower |
  - Order several sets to get more copies
  - Standard boards are 1.6 mm thick. That's fine for a first board; a thinner 0.8 mm option exists for the final band.
- OSH Park boards come with **ENIG (gold) finish** as standard, which is good for skin contact, pogo pads and hinge contacts (sweat corrodes other finishes)
- Chip on top, pads on the edges, bottom mostly solid GND copper
- Stencils come from a separate company (e.g. OSH Stencils) if using the hot plate

### Tools
Fine-tip temperature-controlled iron, **flux** (most important), solder wick, fine tweezers, magnifier or USB microscope. Optional: hot plate (~$30) + solder paste, hot-air station.

### KiCad learning path
1. One "first PCB" tutorial start to finish (e.g. DigiKey's, or Phil's Lab on YouTube)
2. Draw the schematic above
3. Lay out the 19 mm board, run DRC, and order it
4. Keep working on firmware while it ships

### Connecting links
**JST-SH (1.0 mm pitch, 4-pin)** is the smallest "small white JST" (~6 x 4.3 x 3 mm header). At 19 mm, JST-GH (1.25 mm, ~8 x 6 mm) also fits two per link; JST-PH (2.0 mm, the one on LiPo cells) is still bulky.
- Pros: the cables act as the band's hinges, links can be rearranged, pre-made cables mean no crimping, the header is hand-solderable, and it matches the Qwiic / STEMMA QT ecosystem
- Cons: rated for relatively few plug cycles, wrist tugging (glue or a 3D-printed shell over the joint helps), and ~3 mm of extra height
- **Decide the pinout early:**
  - Option 1: follow Qwiic exactly (GND, 3.3 V, SDA, SCL). Off-the-shelf sensors plug in, but it needs a 3.3 V regulator and an I2C bus.
  - Option 2: my own pinout (VBAT, GND, ring data, spare). **Label it clearly:** VBAT is up to 4.2 V and can damage a Qwiic part plugged in by mistake.

**Metal rod hinge (watch-bracelet style), no JST:**
| Option | How | Verdict |
|---|---|---|
| A: rods hold, wires carry | Rods/spring bars for the hinge; signals cross on thin silicone wire (34–36 AWG) or a small flex PCB that bends around the hinge axis | **Start here**. Reliable, but links are permanently connected. |
| B: rods carry power | Rod fixed in one link, spring contact in the other. Gold plating. Realistically 2 rods (VBAT, GND). | Sliding contacts wear and can drop out (brownout resets, corrupted data). Test it first. |
| C: pogo pins on a curved pad | Pogo pin presses on an arc-shaped pad centred on the hinge axis. Magnetic versions could snap apart. | Rated for many thousands of cycles. Promising. |
- **Fewer wires makes every option easier:** 3 wires = VBAT, GND + one half-duplex data line (check whether the PY32 USART supports single-wire half-duplex like the STM32's does)
- **Test before committing:** build a 2-link test piece, flex it a few hundred times while the ring sends messages, and count errors

**Ready-made flat cable (FFC) as the bridge (fits Option A: rods hold, cable carries)**
- FFC + small ZIF/FPC connectors on each link: cheap, pre-made, thin
- 6 pins is plenty: **VBAT, GND, SDA, SCL, ring data, spare/2nd GND**. Each conductor handles ~0.5–1 A; the band draws tens of mA. A 6-pin connector is ~8–10 mm wide, so it fits 19 mm.
- Carry both buses: **I2C for control/sensors** (shared ~40 KB/s, pull-ups once on the bus, unique address per link), **ring for compute data**
- Watch out:
  - **Flex life:** FFC is mostly made for fold-once use. The rod takes the load; give the cable a gentle loop around the hinge axis, never a sharp crease.
  - **ZIF connectors:** ~20–50 insertions. Fine for a band assembled once, bad for rearranging often.
  - **Pitch:** 1.0 mm is much easier to hand-solder than 0.5 mm
  - **Type A vs Type B** (contacts same side vs opposite sides at the ends): match the connectors or the pinout comes out mirrored
- Later: design my own **OSH Park flex PCB** (Kapton) bridge with exactly my pinout
- **Weather (sweat, rain, hand washing, UV, snags):** the exposed cable is the weak point
  - **Hide it:** route the cable inside the hinge knuckle (like a laptop display cable), under overlapping links like a watch bracelet, or under a 3D-printed shell / TPU-silicone sleeve
  - **Tougher materials:** polyimide (Kapton) over cheap PET FFC; ENIG gold contacts (OSH Park default)
  - **Seal:** silicone or UV resin over each connector after assembly (corrosion starts at contacts); conformal coating on the link boards, leaving needed contacts bare
  - First version: polyimide flex hidden in covered knuckles, sealed connectors. Then the flex test, and wear it for a week.

### Power and charging
- **Protection:** small LiPo pouch cells usually come with a protection board already attached ("with PCM"). Standalone 1S DW01 + 8205 strips are a few mm wide.
- **Charging:** use the small charger breakout boards I already have. To check whether one fits, I need its size (vs 19 mm), its chip (TP4056, TP4057, MCP73831...) and its charge current.
- **Charge current ≈ 1x the cell capacity per hour or less:** 15 mAh cell → ~15 mA, 100–150 mAh cell (under the OLED face) → ~100 mA. Most modules ship set to 500 mA–1 A, too high for small cells, so swap the PROG resistor.

**Battery plan: ~50 mAh LiPo pouch** (dimensions not checked yet)
- Pouch cells are named by size: **TTWWLL** = thickness (in 0.1 mm), width, length. "401515" = 4.0 x 15 x 15 mm.
- 50 mAh cells are typically about **400–1000 mm³**, e.g. 401515 or 501212 class. Check the listing.
- **The protection board on the tab end adds ~2–4 mm of length.** A 15 mm cell + PCM ≈ 18 mm, just inside a 19 mm link. Measure the whole thing, not just the cell.
- **Considering 100 mAh instead** (roughly double the runtime). Sizes to search: 302020, 402020, 501520, always "with PCM". Rough capacities 70–130 mAh, check the listing. At 20 mm + PCM these are ~23 mm long, so they **don't fit a 19 mm link**: they need a bigger battery link. Charge at ≤100 mA (~12 kΩ PROG resistor on a TP4056).
- Estimated draw of the two-board breadboard with the OLED on: ~15 mA (not measured). The OLED is the biggest part of it, so a screen timeout saves the most.
- **Charge at ≤50 mA.** On a TP4056 board: I = 1200 / R_PROG (in ohms). The stock 1.2 kΩ = 1 A, **far too much**. Use ~24 kΩ (50 mA) or ~30 kΩ (40 mA). Other chips use different formulas: MCP73831 is 1000 / R.
- Rough runtime: 5 links awake at ~3 mA each = 15 mA → **~3 hours awake**. Much longer if links sleep when idle (measure real current in Phase 0).

**Checking my USB-C charger boards (do this):**
1. Measure L x W x H with calipers. It must fit **19 x 19 mm** (with room for the link connector). The USB-C receptacle alone is ~9 mm wide x ~7 mm deep x ~3.2 mm tall.
2. Read the chip: TP4056 (SOP-8), TP4057/TP4054 (SOT-23), MCP73831...
3. Find the PROG resistor and read its marking (e.g. "122" = 1.2 kΩ) to work out the charge current
4. Look for protection: a 6-pin DW01 + 8-pin "8205A". If it has none, the cell's own PCM must do it.
5. If the board is too big (the common TP4056 USB-C module is ~25 x 17 mm), options: make the charger part of the bigger OLED face link, or copy its circuit onto my own 19 mm charging link
- Best place for the USB-C port: the **end link next to the clasp** (the only link with a free end), or under the OLED face pointing sideways (a USB-C plug is ~8.3 mm wide)
- If I ever design my own charging link: 6-pin power-only USB-C (hand-solderable, and I don't need data since the PY32 has no USB), **2 x 5.1 kΩ on CC1/CC2 to GND (required, or USB-C chargers won't send power)**, MCP73831 or TP4054 (SOT-23-5, R_prog = 1000 / current in amps), and DW01 + 8205 protection

### Input links (at 19 mm)
**Decision for the wearable: two buttons**, one to **move** (step to the next item) and one to **click** (select). The trackpad stays a learning project (Phase 2).
- Parts: 2 small tactile switches. **Side-push SMD switches** (~3–4 mm) on the link edge work like watch buttons; top-push 3x4 mm switches work too. Both fit a 19 mm link with lots of room.
- Wiring: each switch from a GPIO (internal pull-up) to GND. **Pin interrupts (EXTI) can wake the chip from stop mode**, and the switches use zero current while idle.
- Firmware: debounce with a timer. Get more out of 2 buttons with **long press** (e.g. move = go back / move the other way) and **double press**. Menus should wrap around so "move" always reaches everything.
- Simple 2-button UIs like this are proven on watches and small gadgets. Design the OLED menus around them.

Other options considered:
- **Easiest:** copper touch pads on the PCB, read by a TTP223 chip or by the PY32 in software (charge a pin and time the discharge; a finger makes it slower)
- **MPR121** (12 channels, I2C) for a ring of pads like a scroll wheel. Too big as a module, but fine in a bigger link.
- **BlackBerry optical trackpad:** an optical finger-navigation sensor (ADBS-A320 family, I think) over I2C, plus a motion interrupt pin
  - Easy for the PY32 to talk to
  - Hard parts: the tiny ~0.4 mm flex connector on the bare part, and it needs ~1.8/2.8 V (regulator)
  - Use a **breakout board** for Phase 0. Solder Party's open-source BB Q20 keyboard (BlackBerry Classic keyboard + trackpad) firmware has a driver to port. (The Q10 has no trackpad.)
  - The bare sensor in a link needs a 2-sided board. Do it last.
  - **Difficulty: medium. Do it after I2C works with the OLED.** I2C register setup with thin docs, 1.8 V + 3.3 V supplies, level shifting.
  - **Names/search terms:** "optical trackpad" / **optical finger navigation (OFN)** sensor. Searching "trackpad" keeps showing the ball. Search by phone model instead: **Bold 9700** (first Bold with the pad; the 9000 had the ball), Bold 9900, Curve 9360, 9790, Classic (Q20). The full Solder Party board is "BBQ20KBD". On eBay, add `-trackball`.
  - **Source: eBay, US sellers** (faster, no import fees). Found "BlackBerry Bold 9700 Trackpad Trackball OEM A Grade": confirm the photo shows the flat pad. Buy 2 (the connector is fragile).
  - Community notes: [stolen/blackberry_trackpad](https://github.com/stolen/blackberry_trackpad) has a connector pinout: I2C at **0x3B**, MOTION_N interrupt, SHUTDOWN tied to GND, 1.8 V and 3.3 V supplies. Registers look like the ADNS3060 mouse chip. [Hackaday](https://hackaday.io/project/167075/log/166999): polling worked; the 1.8 V interrupt needed level shifting and was unreliable. Different BlackBerry models used different modules, so **confirm the pinout matches the 9700 module**.
  - **Plan: solder straight to the module's 20-pin connector** (~0.4 mm pitch) instead of using the flex cable. Only ~7 wires: GND, 1.8 V, 3.3 V, SDA, SCL, MOTION (optional, can poll), SHUTDOWN.
    - 36–40 AWG enamelled magnet wire, tinned tips, lots of flux, fine tip, magnifier/USB microscope
    - Skip every other pin first if possible; multimeter-check neighbouring pins for shorts before power
    - Strain relief: Kapton tape + glue/UV resin, or a tug rips the pad off
    - Short heat: the sensor has a plastic lens
    - Practise on the TSSOP-20 adapters first, then a spare module
    - Later option: a small OSH Park breakout PCB with the mating connector

### Band OS (instead of Linux)
- **Shell** over UART on the head link (`ls`, `cat`, `write`, `run`, `ping link 3`). Fits in a few KB.
- **LittleFS** filesystem (survives power loss) on part of the internal flash, or on an **SPI flash chip** (W25Q series, 1–16 MB) in a "storage link"
- **FreeRTOS** fits for running several tasks at once. Larger systems like Zephyr are tight in 8 KB.
  - Kernel ~5–10 KB flash. Each task needs its own stack (~256–512 B), so realistically **4–6 small tasks** with room for buffers (OLED framebuffer is 1 KB). Official Cortex-M0 port (`ARM_CM0`), SysTick as the tick.
  - **Head node: yes** (shell, ring traffic, OLED, input). **Compute nodes: probably not**: a plain loop + UART interrupts is simpler and saves RAM.
  - The idle hook gives the load measurement for the activity LED.
  - Order: bare-metal ladder first → ring with loop + interrupts → optionally write my own tiny cooperative scheduler (~100 lines) → FreeRTOS on the head node.

### What it does (still undecided)
Idea: a **menu system** on the OLED, scrolled with the 2 buttons (or the trackpad). One item shows the cores as a cool animated feature.
- **Small first menu: Clock, Cores, Render, Links.** Each one exercises a different part of the system, so building the menu drives the firmware forward.
  - **Cores:** animated load bars + the RGB wave travelling the ring
  - **Render:** Mandelbrot / ray tracer drawn in strips, each tinted by the link that computed it (same code as the scaling experiment)
  - **Links:** ping each link, show type, battery voltage, asleep or awake
  - **Clock:** RTC or timer
- Later: stopwatch/timer, battery level, flashlight (all LEDs white), small games (snake, reaction time), shell over serial when plugged into a PC, steps (with the IMU)

### IMU link
- I2C, shares the bus with the OLED. Common parts: LSM6DS3, BMI270, MPU-6050 (old but everywhere)
- Raise-to-wake, step counting, tap gestures, tilt-to-scroll menus
- Many IMUs can **wake the PY32 from sleep with an interrupt** (battery life)
- Start with a breakout: bare IMUs are tiny LGA packages (pads underneath, as hard as QFN)
- Gesture detection (flick, tilt, shake) in fixed-point math on the PY32s is worth doing even without a radio: show the gestures on the OLED

### Custom add-on links
Idea: the band is a chain of **vape-compute links** (PY32), and **custom links can be added into the chain**: solar, IMU, radio, display, touch/buttons, battery. Same 19 mm size and same connector at each end, so any add-on goes anywhere in the band.
- Two ways an add-on link can join:
  - **With its own PY32**: it joins the ring like any compute link and handles its own part (e.g. reads the IMU, detects gestures, reports solar input). Fits the vape-compute idea best, and keeps the head link's work down.
  - **Passive, on the shared I2C bus**: just the sensor/part, driven by the head link. Simpler, fewer parts.
- **Link discovery:** each link reports its type when the head pings the ring, so the **Links** screen shows what's attached (e.g. L1 compute, L2 solar, L3 IMU).
- Power: every link sits on the shared VBAT/GND, so a solar or battery link feeds the whole band.

### Solar link
- 19 mm link fits ~**2–3 cm² of cell**
  | Light | Power (rough) | vs. the band |
  |---|---|---|
  | Direct sun outdoors | ~10–40 mW at best, less on a wrist at an angle | Meaningful: a few mA to top up the battery |
  | Bright office indoors (~300–500 lux) | ~20–50 µW (~10 µA) | Hundreds of times less than 5 links awake (~15 mA) |
  | Under a sleeve | ~0 | |
- Solar watches work because quartz draws µW. The band draws mW awake, so **solar can't run the compute**. It can cover **sleep current** (if links sleep at µA levels, indoor light might break even when idle) and stretch standby, plus real top-ups outdoors.
- **Never wire a cell straight to a LiPo.** Use a harvesting charger: **TI BQ25570 / BQ25504** (MPPT, cold start from a dead battery, LiPo protection). Small QFNs, so **start with a breakout**.
- **First measure real sleep current in Phase 0**: that number decides whether indoor light can keep up with an idle band.
- Fun display: live solar input (µW/mW) and "gaining / losing power" on the Links screen.

### Radio / phone peripheral (thinking about it, not decided)
**Tension:** the point is the vape-class chips. Rule if I add a radio: **the PY32s stay the brain and the cluster; the radio is an accessory link**, like the OLED. The band is useful without it (clock, stopwatch, cores, render, steps).

What would make it actually useful: **IMU + pair to a phone and use it as a controller.**

| Option | How | Can do | Trade-off |
|---|---|---|---|
| **1. Dumb radio the PY32 drives** | **nRF24L01+** (SPI, no Bluetooth software inside) + the "bit-banging BLE" hack (Dmitry Grinberg): PY32 code builds BLE advertisement packets, the radio transmits them | **Broadcast only:** phone scanner app (nRF Connect) sees core activity, battery, steps | Most in the vape-chip spirit. **Can't connect, so no controller**: phones scan slowly/throttle, so it's laggy as input |
| **2. BLE module as a peripheral** | nRF52 module (nRF52810/52832, e.g. E73-type), or an AT-command BLE module confirmed to support HID. PY32 head tells it what to send over UART | Connections, **BLE HID** (controller), two-way data | That chip is itself stronger than a PY32. nRF52 firmware (Nordic SDK / Zephyr) is a big jump |
| ESP32 | Wi-Fi + BLE | Everything | Overkill: power-hungry, big, dwarfs the PY32s. No. |

- **The controller idea needs option 2** (a real connection, BLE HID). Work split:
  | Part | Job |
  |---|---|
  | IMU link | Senses motion |
  | PY32 links | Read IMU + buttons/trackpad, filter, detect gestures, run the menu and cores display |
  | BLE link | Takes finished input events from the PY32 head over UART, sends them to the phone as HID |
- Controller uses: air mouse (tilt = cursor, button = click), wrist-flick to skip a track / turn a page, tilt steering as a gamepad, trackpad scrolling. As HID it needs **no phone app**: media remote, camera shutter, page turner, mouse.
- Data uses (option 2, custom BLE service): phone app, or a **Web Bluetooth** page (Chrome on Android, not iPhone) showing the cores live. Phone notifications to the band: iPhone has ANCS built in, Android needs a companion app.
- **nRF24L01+ size:**
  | Version | Size (approx.) | Fits 19 mm? |
  |---|---|---|
  | Bare chip (QFN-20) | 4 × 4 mm | Yes, but needs 16 MHz crystal, RF matching and an antenna: RF layout is its own skill. Not for a first board. |
  | Common green module (zig-zag antenna, 2×4 header) | ~15 × 29 mm | No, but fine for breadboard testing of the beacon hack |
  | Mini SMD module (e.g. Ebyte E01-ML01S style) | ~12–18 mm a side | Likely, check the listing |
  - Antenna away from the skin (wrist is mostly water) and the metal hinge rods; toward the outside edge
  - Many cheap modules use the **Si24R1** clone: mostly compatible, but the BLE hack may behave differently
  - ~12 mA transmitting, but beacons are short bursts, so the average is low
- **Order if I do it:** band working on its own (ring, OLED, menu, buttons) → IMU → radio link (HID media remote is the most useful for the least phone-side work)
- A tiny **Forth or BASIC** interpreter would let me type programs into the band itself
- The head link sends jobs around the ring to the compute links
