## Notes: chip, architecture, Phase 0 plan, compute estimates (written with Claude)

### My learning goals
- Get closer to the metal, using lower-level languages (**C**, firmware written myself)
- Understand embedded systems more deeply
- Design my own board, made by **OSH Park**

Bare-metal ladder, one rung at a time:
1. Blink using the LL library
2. Blink using **registers only** (no vendor library)
3. Write my own **startup file + linker script** (vector table, reset handler, copying .data, zeroing .bss)
4. Read the compiler's output (`arm-none-eabi-objdump -d`) and write a small function in **Thumb assembly**

### The chip: Puya PY32F030K28U6TR (LCSC C3018718)
- Arm Cortex-M0+ at 48 MHz, **no FPU** (floating-point math is done in software, which is slow)
- 64 KB flash, **8 KB SRAM**
- Runs on 1.7–5.5 V, so it can run straight off a lithium cell (3.0–4.2 V) with no regulator
- 30 GPIO, QFN-32 (5x5 mm)
- 2x USART, 2x SPI, 1x I2C, 2x comparators, timers, CRC, sleep/stop modes
- ADC: LCSC says "1 channel". I think the real part has about 10 input channels on one ADC, but that's unconfirmed: **check the datasheet** https://www.lcsc.com/datasheet/C3018718.pdf
- Not confirmed that a Geek Bar Pulse uses this exact chip. Vape chips are often relabeled or unmarked and can change between batches, so buy raw chips or dev boards.
- **Decision:** buying PY32F030 dev boards (no source of used vapes). The idea is still building with these cheap, vape-class chips, not swapping in stronger ones.
- How it compares to boards I already have: very close to the **STM32 / Blue Pill** (STM32F103, Cortex-M3, 72 MHz, 20 KB RAM). Puya modelled the PY32F030 on ST's STM32F030, so the registers and Puya's HAL/LL libraries look familiar. The main differences: less RAM, slower, **no USB**. The ESP32 (240 MHz, ~520 KB RAM, FPU, Wi-Fi) isn't comparable.
- Can't run Linux: that needs ~8–32 MB of RAM and normally an MMU. This chip has 8 KB and no MMU. It can run a small "band OS" instead (see the Phase 1 notes).
  - RAM is the real wall: there's no external memory bus to add more. Storage could be fixed (SPI flash link), but that doesn't help without RAM.
  - Chaining doesn't pool RAM: 4 chips = four separate 8 KB pockets, not 32 KB.
- **Part numbers decoded** (e.g. PY32F030**K28T6**): K = 32 pins, 8 = 64 KB flash, T = LQFP (U = QFN), 6 = -40 to 85 °C. The dev boards I ordered use the **K28T6 (LQFP-32)**; K28U6 is the same chip in QFN.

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
1. ✅ Ordered (Dec 15, 2026): **4** PY32F030K28T6 dev boards (AliExpress) and a DAP-Link. 4 = test one link with 2, ring of 3, 1 spare (in case one gets locked or hit with 5 V). Order more later at ~$2 each if needed. See the shopping list below.
   - While they ship: test the DAP-Link on my unused **Blue Pill** (flash a blink, try the serial port). Then only the chip is new when the PY32s arrive.
   - Set up the toolchain (arm-none-eabi-gcc, pyOCD, py32f0-template) and build blink without hardware. Read the datasheet/reference manual sections on GPIO, RCC and USART.
2. Get blink running. Toolchain: the open-source **py32f0-template** (GCC + pyOCD + Puya libraries) is the most common starting point. Community Arduino/PlatformIO support exists but is less mature.
3. Make the board's LED show **load by brightness** (see "Activity display" below)
4. Wire 3 boards in a USART ring and pass a message around (each board adds its ID)
5. Measure the real top baud rate over ~15 cm of wire
6. Split a job: the head board sends work out, the others compute and send results back (Mandelbrot, see below)
7. Add the **0.96" 128x64 I2C OLED** to the head board and draw a load dashboard (one bar per link). Optionally try capacitive touch pads (TTP223 modules).
8. Power everything from one Li-ion cell plus a protection board / TP4056 USB-C charger module, and measure current draw
9. Only after that (or in parallel, while boards ship): design the first 19 mm (0.75") link PCB. See [CLAUDE_PHASE_1.md](CLAUDE_PHASE_1.md)

**If the PY32 boards are late:** start steps 4–7 on Blue Pills. Most of the code ports across. To make sure it will fit the PY32, stay within 8 KB of RAM and don't use USB.

### How programming works
```
[ PC ] --USB--> [ DAP-Link programmer ] --4 wires: SWDIO, SWCLK, GND, 3V3--> [ dev board with the PY32F030 on it ]
```
The chip is already on the dev board. Bare chips are only needed for my own PCBs (Phase 1), and they're programmed the same way through SWD pads.

- **DAP-Link** = Debug Access Port link. It speaks **CMSIS-DAP** (Arm's standard USB debug protocol) to the PC and **SWD** (Serial Wire Debug, Arm's 2-wire debug/programming interface) to the chip. It's only a programmer: no target chip included.
- **SWD wiring** (same name to same name):
  | DAP-Link | Board |
  |---|---|
  | SWDIO | SWDIO / SWIO (PA13) |
  | SWCLK | SWCLK / CLK (PA14) |
  | GND | GND |
  | 3V3 | 3.3V (**not 5V**) |
  - Blue Pill: 4-pin header on the end opposite the USB port.
  - Don't power the board from USB and the DAP-Link at the same time.
  - Blue Pill gotcha: many have clone chips (CKS32/GD32). If pyOCD complains about the chip ID, that's probably why.
- **One DAP-Link is enough.** Move the SWD wires board to board to flash, and connect its serial port to the head node. A second one is optional: debug both ends of a link at once, or watch two consoles.
- **Chaining is separate from programming:** ring links are jumper wires from TX to the next board's RX, with GND shared between all boards. Power the chain from one source if possible.

### Shopping list
| Item | Qty | Where | Notes |
|---|---|---|---|
| PY32F030 dev/core boards | 4 ✅ ordered | AliExpress (~$2–3.25) | PY32F030K28T6. Check that the chip says PY32F030 and that the SWD pins are on headers. Headers may come loose (I solder them). Any USB-C port on the board is power only. Two 16-pin rows (looks Feather-like, but isn't Feather-compatible); I only use ~6–8 pins. |
| DAP-Link (CMSIS-DAP) programmer | 1 ✅ ordered | Amazon (fast) | Needs SWDIO/SWCLK/GND/3V3. **Bonus if it has TX/RX (virtual serial port)**: then it's also my USB-serial adapter for printf and the shell. Power boards from 3.3 V, not 5 V. |
| PY32F030F18P6TU bare chips (TSSOP-20) | 10 | AliExpress (~$2 for 10) or LCSC C3018715 (~$0.33 each) | For hand-soldering practice and Phase 1. Watch for PY32F002/F003 being passed off as F030. |
| SOP20/SSOP20/TSSOP20 to DIP adapters (0.65/1.27 mm) | 20 | AliExpress | Use the **0.65 mm** side. Line up chip pin 1 with pad 1. |
| 2.54 mm male header strips | a few | Amazon | For the adapters (usually not included) |
| 100 nF + 1–4.7 µF capacitors | 1 of each per bare chip | Amazon/AliExpress assortment or LCSC | Bare chips need decoupling; dev boards already have it |
| Female-female jumper wires | 1 kit | Amazon | SWD and ring wiring |
| Breadboard + jumper wires | 1 set | Amazon | |
| TP4056 USB-C charger module + small LiPo | 1–2 | Amazon / AliExpress | Too big for the band, but fine for the breadboard |
| JST-SH 4-pin cables | a few | Amazon / AliExpress | For trying link-to-link connections |
| Flux, solder wick, fine tweezers, magnifier | | Amazon | Needed for Phase 1 |
| 0.96" 128x64 I2C OLED | 1 | Already have | |

Price check: ~$2–3.25 per board on AliExpress is normal. Amazon was ~$18 per board (mid-2025), and Newegg/Fruugo ~$6–14 (shipping from China anyway). LCSC also sells an official Puya PY32F030 starter kit (C5161948).

US options were thin when I checked (Dec 2026). The Amazon US PY32F030 listing had no offers. Worth searching Amazon for the **EmbedFire PY32F030** board (~$7+). eBay mostly has the PY32F003 (sibling chip: 32 KB flash, 4 KB RAM), which is OK for learning.

**AliExpress tips**
- The headline price is often for the cheapest variant. Select the exact variant and check the price again.
- Pick a seller with a high rating, lots of units sold, and reviews with photos.
- Check the estimated delivery date before buying. "Choice" items are often fastest (~1 week to the US).
- The US ended the duty exemption for low-value packages in 2025, so check import charges in the final total.
- Pay by credit card or PayPal. Don't confirm receipt until the boards work. Open a dispute if the guaranteed date passes.
- Mid-December shipping is slow. **Chinese New Year is Feb 6, 2027**, and sellers pause for about 2 weeks around it.

### Activity display (show what each chip is doing)
- **Measure load:** time spent idle in `WFI` (sleep until interrupt) versus awake. load = 1 − idle time / total time. With FreeRTOS, use its idle hook.
- **Per-link LED:**
  - Phase 0: the dev board LED, brightness = load (PWM).
  - Phase 1: an RGB LED with colour = state (blue idle, green computing, yellow sending/receiving, red error). A job then looks like a wave of colour going around the band.
  - Keep each LED at ~1–2 mA. LEDs can easily use more power than the chips.
- **OLED dashboard on the head link:** each link adds its load to a small status packet that goes around the ring a few times per second.
  ```
  L1 ████████░░ 80%
  L2 ██████████ 100%
  L3 ███░░░░░░░ 30%
  L4 ░░░░░░░░░░ sleep
  ```

### The OLED: 0.96" 128x64, I2C
- Typical module ~27 x 27 mm, bigger than a 19 mm link, so it is the one exception or gets swapped for a smaller OLED (see Phase 1). Measure mine.
- 4 pins: GND, VCC, SCL, SDA. Usually address **0x3C**. Most modules accept 3.3–5 V.
- Framebuffer = 128 × 64 / 8 = **1 KB** (1/8 of the RAM)
- At 400 kHz I2C, a full frame takes ~25 ms, so about 30 fps max. Plenty for a dashboard.
- **Check the controller:** usually SSD1306, sometimes SH1106 (needs a slightly different driver, pixels shifted by 2 columns)
- Only update the 8-row "pages" that changed. Use dark backgrounds, because OLEDs only use power for lit pixels.
- Give the OLED its own I2C connection from the head link, separate from any band-wide I2C, so screen updates don't slow down link traffic.

### 11-day plan (time off)
| Days | Goal |
|---|---|
| Before | Order the dev boards (AliExpress) and the programmer + tools (Amazon) |
| 1 | Unbox, connect the programmer, blink. (If the boards haven't arrived: Blue Pills, or start Phase 1 design.) |
| 2–3 | Load LED, one-board UART, ring of 3, measure top baud rate |
| 3–5 | KiCad tutorial, then link schematic + 19 mm layout. **Order the PCBs from OSH Park (Super Swift) and the chips/passives (DigiKey/Mouser for speed) by day 5**, ideally before 11 AM on a Monday |
| 6–9 | Firmware while the boards ship: ring protocol, shell, split Mandelbrot, OLED dashboard |
| 10–11 | If the boards have arrived: solder one link and get it blinking |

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
- So 2–3 isn't a hard cluster limit: it's the limit for data-heavy jobs over USART. Compute-heavy jobs keep scaling, and SPI moves the limit.
- **Experiment with my 4 boards:** run the same job on 1, 2, 3 and 4 chips and measure where Mandelbrot stops speeding up. Then run a math-heavy job (ray tracer) and watch it keep scaling.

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
