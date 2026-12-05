### 12/04/2026

9:07 PM

Initially I wanted to find a bunch of discarded vapes (same model) and then them apart to build this thing

But I think it would be easier to just buy the chips raw/not soldered to a board

I still need to think about this and surface mount soldering by a heated plate is still beyond my skills right now

Not the soldering but the schematic understanding, PCB design

But I want to think about it

Each link could do something unique but be bridged in terms of power and extra battery cells kind of thing

One link could be a tiny touch pad for example

I saw a thumbnail computer thing someone made before that was like a mouse pretty much that was neat

---

## Notes: chip, architecture, Phase 0 plan, compute estimates (written with Claude)

### The chip: Puya PY32F030K28U6TR (LCSC C3018718)
- Arm Cortex-M0+ at 48 MHz, **no FPU** (floating-point math is done in software, which is slow)
- 64 KB flash, **8 KB SRAM**
- Runs on 1.7–5.5 V, so it can run straight off a lithium cell (3.0–4.2 V) with no regulator
- 30 GPIO, QFN-32 (5x5 mm)
- 2x USART, 2x SPI, 1x I2C, 2x comparators, timers, CRC, sleep/stop modes
- ADC: LCSC says "1 channel". I think the real part has about 10 input channels on one ADC, but that's unconfirmed: **check the datasheet** https://www.lcsc.com/datasheet/C3018718.pdf
- Not confirmed that a Geek Bar Pulse uses this exact chip. Vape chips are often relabeled or unmarked and can change between batches, so buy raw chips or dev boards.

### Band architecture idea
Run 4 wires through every link: **VBAT, GND, RING_TX→RX, (spare/I2C or SPI clock)**

How the links could talk:
| Option | Wires | Speed (rough) | Notes |
|---|---|---|---|
| USART ring | 2 | ~1–2 Mbit/s, about 100–200 KB/s | Each chip forwards to its neighbour. Simplest, and true "chain compute" |
| I2C bus | 2 | 400 kbit/s, about 40 KB/s | Easy to add or remove a link, but every link shares the bus |
| SPI | 3–4 | ~12 Mbit/s, about 1.5 MB/s | Fastest. One chip has to be in charge (master) |

Link types: compute, battery (cell + protection), touchpad/buttons, display, sensor (IMU, heart rate).

### Phase 0: breadboard prototype (no PCB design yet)
1. Buy 4–5 PY32F030 dev boards (~$1–3 each) and a SWD programmer (ST-Link clone or DAP-Link)
2. Get blink running. Toolchain: PlatformIO or Arduino with community PY32 support, or the Puya SDK with pyOCD
3. Wire 3 boards in a USART ring and pass a message around (each board adds its ID)
4. Measure the real top baud rate over ~15 cm of wire
5. Split a job: the head board sends work out, the others compute and send results back (Mandelbrot, see below)
6. Add one "special" link: a small OLED (SSD1306 over I2C) or capacitive touch pads
7. Power everything from one Li-ion cell plus a protection board, and measure current draw
8. Only after that: learn KiCad and make the small round link boards

### Compute estimates per chip (my rough estimates, not measured)
- Integer: ~30–40 MIPS (48 MHz, ~1 instruction per clock, minus flash wait states)
- Fixed-point multiply-accumulate (16-bit math): ~8–10 million per second
- Floating point (software): **~0.5–1 MFLOPS**
- For scale: integer speed is roughly an early-90s 386/486 PC, but with 8 KB of RAM. A Cray-1 did ~160 MFLOPS, and a phone does ~1,000,000 MFLOPS.
- A $1 Raspberry Pi RP2040 (2 cores at 133 MHz, 264 KB RAM) ≈ **5–6 of these chips**. An ESP32-S3 (has an FPU) is faster than that.

### Concrete example: 128x128 Mandelbrot (fixed-point, 8-bit output = 16 KB)
- One chip: ~16k pixels × ~30 iterations × ~20 cycles ≈ 10M cycles → **~0.2 s**
- Every pixel the other chips compute has to travel back to the head (up to 16 KB), and data can move while chips compute
  - USART at 1 Mbaud ≈ 100 KB/s → moving all 16 KB ≈ 160 ms
  - SPI at ~12 MHz ≈ 1.5 MB/s → ≈ 11 ms

| Chips | Compute | Transfer over USART | **Total, USART** | Transfer over SPI | **Total, SPI** |
|---|---|---|---|---|---|
| 1 | 200 ms | 0 | **200 ms** | 0 | **200 ms** |
| 2 | 100 ms | 82 ms | **~100 ms** | 5 ms | **~100 ms** |
| 4 | 50 ms | 123 ms | **~123 ms** | 8 ms | **~50 ms** |
| 8 | 25 ms | 144 ms | **~144 ms** | 10 ms | **~25 ms** |

**Lesson:** over a slow serial ring, adding chips past 2–3 makes this job *slower*, because moving the data costs more than computing it. Jobs that suit the cluster need lots of math and produce little data.

### Concrete example: 128x128 ray-traced spheres (software float)
- ~300 floating-point operations per pixel × 16k pixels ≈ 5M operations → **~7 s on one chip**
- 8 chips → **~0.9 s**, and the 144 ms of transfer barely matters. This is the kind of job that scales.
- In fixed-point math it might be ~1 s on one chip, ~0.15 s on 8

### Other things it could realistically do
- Tiny neural net (784→32→10 digit recognizer, ~25k multiply-adds, int8 weights stored in flash): **~3 ms per digit on one chip**. A bigger net could be split so each chip runs one layer, like an assembly line.
- Each link handles its own sensor or input in parallel. This is the most practical benefit: a touch link, an IMU link and a display link each do their own work so the head chip doesn't have to.
- Sleep links you aren't using: 8 links at a few mA each (check the datasheet's run current) still run for hours on a ~500 mAh vape cell.

### Limits to keep in mind
- 8 KB RAM per chip: a 128x128 8-bit image (16 KB) doesn't fit in one chip. Render it in strips and stream them to the display.
- No FPU, so stick to fixed-point math where you can
- Honest take: in raw speed, an 8-link band ≈ one RP2040. Its value is modularity, parallel I/O, power gating, novelty and what you learn building it, not number crunching.
