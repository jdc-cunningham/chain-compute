# Two boards. Board 1 can run head or menu, board 2 runs node.
#   make              build both
#   make flash-head   board 1 (with the OLED).  DAP-Link DIO/CLK must be on board 1
#   make flash-menu   board 1, menu prototype instead of head
#   make flash-node   board 2 (no display).     DAP-Link DIO/CLK must be on board 2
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
VPATH  := src:$(OLED):$(V)/ll/src:$(V)/device

CFLAGS := -mcpu=cortex-m0plus -mthumb -Os -g -std=c17 -Wall -Wextra \
          -ffunction-sections -fdata-sections -MMD -MP \
          -DPY32F030x8 -DUSE_FULL_LL_DRIVER \
          -Isrc -isystem $(OLED) -isystem $(V)/cmsis -isystem $(V)/device -isystem $(V)/ll/inc
LDFLAGS := -mcpu=cortex-m0plus -mthumb -T$(LD) -specs=nano.specs -specs=nosys.specs \
           -Wl,--gc-sections -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments

.PHONY: all flash-menu flash-head flash-node clean
all: build/head.elf build/menu.elf build/node.elf

build/head.elf: $(HEAD) $(LD)
	$(CC) $(LDFLAGS) $(HEAD) -o $@

build/menu.elf: $(MENU) $(LD)
	$(CC) $(LDFLAGS) $(MENU) -o $@

build/node.elf: $(NODE) $(LD)
	$(CC) $(LDFLAGS) $(NODE) -o $@

build/%.c.o: %.c Makefile | build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.s.o: %.s Makefile | build
	$(CC) -mcpu=cortex-m0plus -mthumb -g -c $< -o $@

build:
	mkdir -p $@

# Silence warnings in code that isn't ours
build/py32% build/system% build/ssd1306% build/ascii%: CFLAGS += -w

flash-head flash-menu flash-node: flash-%: build/%.elf
	$(PYOCD) flash -t $(TARGET) --pack $(V)/Puya.PY32F0xx_DFP.1.1.7.pack $<

clean:
	rm -rf build

-include $(wildcard build/*.d)
