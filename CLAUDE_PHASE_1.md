## Notes: Phase 1, first link PCB and band hardware (written with Claude)

Goal: design and hand-assemble my first PCB, a **19 x 19 mm (0.75") compute link** with a PY32F030 on it. Phase 0 (breadboard) is in [CLAUDE_PHASE_0.md](CLAUDE_PHASE_0.md).

### Form factor: 0.75" square links (changed from 0.5")
- Link size: **19.05 x 19.05 mm (0.75") max**
- **Every link is the same size**, with the same connector pads at each end, in the same positions, so any link plugs into any other
- Breakout boards are only for the breadboard. In the band, every part is the **bare part on my own link PCB**.
- Open question: the **0.96" 128x64 OLED** (~27 x 27 mm module, ~26.7 x 19.3 mm bare glass) doesn't fit 19 mm. Either it stays the one exception (a watch face over the band), or I switch to a smaller OLED (0.42–0.66": 72x40 to 64x48 pixels) that fits a link. Decide.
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
- Buying new means I choose the package: **TSSOP-20 PY32F030** (I believe the F030F series, **confirm the exact part number and stock on LCSC**)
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

### Power and charging
- **Protection:** small LiPo pouch cells usually come with a protection board already attached ("with PCM"). Standalone 1S DW01 + 8205 strips are a few mm wide.
- **Charging:** use the small charger breakout boards I already have. To check whether one fits, I need its size (vs 19 mm), its chip (TP4056, TP4057, MCP73831...) and its charge current.
- **Charge current ≈ 1x the cell capacity per hour or less:** 15 mAh cell → ~15 mA, 100–150 mAh cell (under the OLED face) → ~100 mA. Most modules ship set to 500 mA–1 A, too high for small cells, so swap the PROG resistor.

**Battery plan: ~50 mAh LiPo pouch** (dimensions not checked yet)
- Pouch cells are named by size: **TTWWLL** = thickness (in 0.1 mm), width, length. "401515" = 4.0 x 15 x 15 mm.
- 50 mAh cells are typically about **400–1000 mm³**, e.g. 401515 or 501212 class. Check the listing.
- **The protection board on the tab end adds ~2–4 mm of length.** A 15 mm cell + PCM ≈ 18 mm, just inside a 19 mm link. Measure the whole thing, not just the cell.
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

### Band OS (instead of Linux)
- **Shell** over UART on the head link (`ls`, `cat`, `write`, `run`, `ping link 3`). Fits in a few KB.
- **LittleFS** filesystem (survives power loss) on part of the internal flash, or on an **SPI flash chip** (W25Q series, 1–16 MB) in a "storage link"
- **FreeRTOS** fits for running several tasks at once. Larger systems like Zephyr are tight in 8 KB.
- A tiny **Forth or BASIC** interpreter would let me type programs into the band itself
- The head link sends jobs around the ring to the compute links
