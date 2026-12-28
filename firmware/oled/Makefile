# Same commands as ../Makefile: make, make flash, make disasm, make clean
TARGET := py32f030x8
V      := ../vendor
LD     := $(V)/device/$(TARGET).ld
CC     := arm-none-eabi-gcc
PYOCD  ?= $(or $(shell command -v pyocd),$(HOME)/.local/bin/pyocd)

SRCS := $(wildcard src/*.c) $(wildcard lib/*.c) $(wildcard $(V)/ll/src/*.c) \
        $(V)/device/system_py32f0xx.c $(V)/device/startup_py32f030.s
OBJS := $(addprefix build/,$(addsuffix .o,$(notdir $(SRCS))))
VPATH := src:lib:$(V)/ll/src:$(V)/device

CFLAGS := -mcpu=cortex-m0plus -mthumb -Os -g -std=c17 -Wall -Wextra \
          -ffunction-sections -fdata-sections -MMD -MP \
          -DPY32F030x8 -DUSE_FULL_LL_DRIVER \
          -Isrc -isystem lib -isystem $(V)/cmsis -isystem $(V)/device -isystem $(V)/ll/inc
LDFLAGS := -mcpu=cortex-m0plus -mthumb -T$(LD) -specs=nano.specs -specs=nosys.specs \
           -Wl,--gc-sections -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments \
           -Wl,-Map=build/app.map

.PHONY: all flash disasm clean
all: build/app.elf

build/app.elf: $(OBJS) $(LD)
	$(CC) $(LDFLAGS) $(OBJS) -o $@

build/%.c.o: %.c Makefile | build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.s.o: %.s Makefile | build
	$(CC) -mcpu=cortex-m0plus -mthumb -g -c $< -o $@

build:
	mkdir -p $@

# Silence warnings in code that isn't ours
build/py32% build/system% build/ssd1306% build/ascii%: CFLAGS += -w

flash: build/app.elf
	$(PYOCD) flash -t $(TARGET) --pack $(V)/Puya.PY32F0xx_DFP.1.1.7.pack $<

disasm: build/app.elf
	arm-none-eabi-objdump -d $<

clean:
	rm -rf build

-include $(OBJS:.o=.d)
