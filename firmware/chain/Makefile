# Two boards. Board 1 can run head or menu, board 2 runs node.
#   make              build both
#   make flash-head   board 1 (with the OLED).  DAP-Link DIO/CLK must be on board 1
#   make flash-menu   board 1, menu prototype instead of head
#   make flash-node   board 2 (no display).     DAP-Link DIO/CLK must be on board 2
#   make flash-node-bare   node on a bare TSSOP-20 chip: TX leg 11, RX leg 12, LED leg 13
# Request/reply version:
#   make flash-master        dev board 1: sends jobs, shows the answers
#   make flash-master-bare   the same on a bare TSSOP-20 chip: OLED SCL leg 18, SDA leg 19,
#                            Click leg 16, node link TX leg 11, RX leg 12
#   make flash-master-bare-alt   for a chip whose legs 18/19 leak: OLED SCL leg 11, SDA leg 12,
#                            Click leg 16, node link TX leg 5, RX leg 6
#   make flash-worker-bare   any bare TSSOP-20 chip: does whatever job it is asked for
TARGET := py32f030x8
V      := ../vendor
OLED   := ../oled/lib
LD     := $(V)/device/$(TARGET).ld
CC     := arm-none-eabi-gcc
PYOCD  ?= $(or $(shell command -v pyocd),$(HOME)/.local/bin/pyocd)

COMMON := src/board.c src/uart.c src/core.c src/link.c $(wildcard $(V)/ll/src/*.c) \
          $(V)/device/system_py32f0xx.c $(V)/device/startup_py32f030.s
obj     = $(addprefix build/,$(addsuffix .o,$(notdir $(1))))
HEAD   := $(call obj,src/head.c src/oled_i2c.c $(wildcard $(OLED)/*.c) $(COMMON))
MENU   := $(call obj,src/menu.c src/oled_i2c.c $(wildcard $(OLED)/*.c) $(COMMON))
NODE   := $(call obj,src/node.c $(COMMON))
BARE   := $(patsubst build/%,build/bare/%,$(NODE))
MASTER := $(call obj,src/master.c src/packet.c src/oled_i2c.c $(wildcard $(OLED)/*.c) $(COMMON))
MASTERB := $(patsubst build/%,build/bare/%,$(MASTER))
MASTERALT := $(patsubst build/%,build/bare-alt/%,$(MASTER))
WORKER := $(patsubst build/%,build/bare/%,$(call obj,src/worker.c src/packet.c src/jobs.c $(COMMON)))
VPATH  := src:$(OLED):$(V)/ll/src:$(V)/device

CFLAGS := -mcpu=cortex-m0plus -mthumb -Os -g -std=c17 -Wall -Wextra \
          -ffunction-sections -fdata-sections -MMD -MP \
          -DPY32F030x8 -DUSE_FULL_LL_DRIVER \
          -Isrc -isystem $(OLED) -isystem $(V)/cmsis -isystem $(V)/device -isystem $(V)/ll/inc
LDFLAGS := -mcpu=cortex-m0plus -mthumb -T$(LD) -specs=nano.specs -specs=nosys.specs \
           -Wl,--gc-sections -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments

.PHONY: all flash-menu flash-head flash-node flash-node-bare flash-master flash-master-bare flash-master-bare-alt flash-worker-bare clean
all: build/head.elf build/menu.elf build/node.elf build/node-bare.elf build/master.elf build/master-bare.elf build/master-bare-alt.elf build/worker-bare.elf

build/head.elf: $(HEAD) $(LD)
	$(CC) $(LDFLAGS) $(HEAD) -o $@

build/menu.elf: $(MENU) $(LD)
	$(CC) $(LDFLAGS) $(MENU) -o $@

build/node.elf: $(NODE) $(LD)
	$(CC) $(LDFLAGS) $(NODE) -o $@

build/node-bare.elf: $(BARE) $(LD)
	$(CC) $(LDFLAGS) $(BARE) -o $@

build/master.elf: $(MASTER) $(LD)
	$(CC) $(LDFLAGS) $(MASTER) -o $@

build/master-bare.elf: $(MASTERB) $(LD)
	$(CC) $(LDFLAGS) $(MASTERB) -o $@

build/master-bare-alt.elf: $(MASTERALT) $(LD)
	$(CC) $(LDFLAGS) $(MASTERALT) -o $@

build/worker-bare.elf: $(WORKER) $(LD)
	$(CC) $(LDFLAGS) $(WORKER) -o $@

# Same source files, compiled again with the bare chip's pins
build/bare/%.c.o: %.c Makefile | build/bare
	$(CC) $(CFLAGS) -DBARE_CHIP -c $< -o $@

build/bare-alt/%.c.o: %.c Makefile | build/bare-alt
	$(CC) $(CFLAGS) -DBARE_CHIP -DALT_SCREEN -c $< -o $@

build/bare-alt/%.s.o: %.s Makefile | build/bare-alt
	$(CC) -mcpu=cortex-m0plus -mthumb -g -c $< -o $@

build/bare/%.s.o: %.s Makefile | build/bare
	$(CC) -mcpu=cortex-m0plus -mthumb -g -c $< -o $@

build/%.c.o: %.c Makefile | build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.s.o: %.s Makefile | build
	$(CC) -mcpu=cortex-m0plus -mthumb -g -c $< -o $@

build build/bare build/bare-alt:
	mkdir -p $@

# Silence warnings in code that isn't ours
build/py32% build/system% build/ssd1306% build/ascii% build/bare/py32% build/bare/system% build/bare/ssd1306% build/bare/ascii% build/bare-alt/py32% build/bare-alt/system% build/bare-alt/ssd1306% build/bare-alt/ascii%: CFLAGS += -w

flash-head flash-menu flash-node flash-node-bare flash-master flash-master-bare flash-master-bare-alt flash-worker-bare: flash-%: build/%.elf
	$(PYOCD) flash -t $(TARGET) --pack $(V)/Puya.PY32F0xx_DFP.1.1.7.pack $<

clean:
	rm -rf build

-include $(wildcard build/*.d build/bare/*.d build/bare-alt/*.d)
