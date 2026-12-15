## Notes: Phase 2, source and reverse engineer a bare BlackBerry trackpad (written with Claude)

Goal: take a **bare BlackBerry optical trackpad** (a phone replacement part, not a breakout board), work out how to power it and talk to it, write my own C driver for the PY32, and design a small adapter board for it. In the end it becomes a 19 mm **trackpad link**. Phase 1 (first link PCB) is in [CLAUDE_PHASE_1.md](CLAUDE_PHASE_1.md).

Why this fits my learning goals: probing unknown hardware, reading signals on the wire, mapping registers, writing a driver from scratch, and designing a fine-pitch PCB.

### What it is
- An **optical finger navigation (OFN) sensor**: an IR LED lights my thumb and a tiny camera tracks the skin texture moving. It reports relative X/Y motion, like a mouse turned upside down.
- The sensors are from the Avago/PixArt family (**ADBS-A320** or similar, I think; confirm from the chip marking). They talk **I2C** (some variants also SPI) and have a **motion interrupt pin**.
- It likely needs **~1.8 V and/or ~2.8 V**, not raw battery voltage. Confirm before powering it.

### Which trackpad to buy
Phones with an optical trackpad: Bold 9700/9780/9900/9930, Curve 9300/9320/9360/9380, Torch 9800/9810, Classic (Q20). **The Q10 and Q5 have no trackpad.**

| Option | Pros | Cons |
|---|---|---|
| **BlackBerry Classic (Q20) trackpad** | Solder Party's open-hardware BB Q20 keyboard uses it, so there's a schematic (pinout, voltages, connector) and firmware to compare against | Less "pure" reverse engineering, since much of it is documented |
| **Bold 9900 trackpad** | Very common, cheap replacement part | Less documentation, so more true reverse engineering |

Plan: buy **2–3 of one model** (I'll damage at least one). Repair-parts sellers on eBay or Amazon often ship from the US. Optional: a cheap **working used phone** of the same model so I can sniff a live trackpad (step 4).

### Steps
1. **Inspect:** photograph both sides under magnification. Note the sensor chip markings, the flex cable, the connector type, and the pin count/pitch (measure with calipers, or count pins over a known length).
2. **Find documentation:** search the chip marking for a datasheet (Avago OFN datasheets like the ADBS-A320 circulate online) and the Solder Party schematic if it's the Classic. Look for the register map: product ID, motion, delta X, delta Y.
3. **Probe with a multimeter, unpowered:**
   - Continuity to the metal shield = **GND**
   - Pins with capacitors to GND = likely **power** rails
   - Diode-test mode across the LED pins: an IR LED reads about 1.1–1.3 V. A phone camera can see the IR glow when it's lit.
4. **Sniff a live one (if I have a working phone):** clip a **logic analyzer** onto the trackpad's flex pads. Capture power-up, read the voltages with the multimeter, and decode I2C in PulseView: the address, the init sequence, and which registers the phone reads when I move my thumb.
5. **Make an adapter board (OSH Park):** the matching board-to-board connector → 2.54 mm headers, plus LDO regulators for the rails it needs. This is a fine-pitch PCB design and soldering exercise.
   - Fallback if I can't get the connector: solder very thin enamelled (magnet) wire straight to the flex pads.
6. **Bring it up on the PY32:**
   - Power it from a **current-limited supply** so a wrong guess doesn't kill it
   - Scan the I2C bus for its address
   - Read the **product ID register** first (proves communication works)
   - Replay the init sequence, then poll the motion and delta X/Y registers
   - Use the motion pin as an interrupt
7. **Write the driver in C:** init, read motion, apply scaling and acceleration, then move a cursor on the OLED.
8. **Design the trackpad link:** sensor on top, PY32 + LDOs + passives on a 19 mm 2-sided board. Document the pinout and register map in this repo.

### Tools to add
| Tool | Why |
|---|---|
| Logic analyzer (~$10–15 "Saleae-compatible" 8-channel) + **PulseView/sigrok** (free) | See and decode I2C/SPI. The key reverse-engineering tool. |
| Multimeter with diode test | Finding GND, rails, LEDs |
| Current-limited bench supply (or a USB one with current limit) | Powering an unknown part safely |
| Calipers | Measuring connector pitch and part sizes |
| Hot-air station | The fine-pitch connector, and desoldering |
| Magnifier / USB microscope | Reading chip markings, inspecting joints |

### Risks
- **The connector can't be found or soldered:** fall back to magnet wire on the flex pads
- **Wrong voltage kills the sensor:** start low, use a current limit, check against the datasheet or the Solder Party schematic
- **ESD:** these sensors are static-sensitive. Ground myself and work on an anti-static mat if possible.
- **The sensor differs from the datasheet I find:** the sniffed live traffic (step 4) is the ground truth

### Deliverables
- Pinout and register map notes (in this repo)
- My own C driver for the PY32
- An OSH Park adapter board, then a 19 mm trackpad link
