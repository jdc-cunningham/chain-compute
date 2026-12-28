# make         build build/app.elf
# make flash   build, then write it to the board through the DAP-Link
# make disasm  show the generated machine code
# make clean   delete build/

TARGET := py32f030x8
PACK   := vendor/Puya.PY32F0xx_DFP.1.1.7.pack
LD     := vendor/device/$(TARGET).ld
CC     := arm-none-eabi-gcc
PYOCD  ?= $(or $(shell command -v pyocd),$(HOME)/.local/bin/pyocd)

SRCS := $(wildcard src/*.c) $(wildcard vendor/ll/src/*.c) \
        vendor/device/system_py32f0xx.c vendor/device/startup_py32f030.s
OBJS := $(addprefix build/,$(addsuffix .o,$(SRCS)))

CFLAGS := -mcpu=cortex-m0plus -mthumb -Os -g -std=c17 -Wall -Wextra \
          -ffunction-sections -fdata-sections -MMD -MP \
          -DPY32F030x8 -DUSE_FULL_LL_DRIVER \
          -Isrc -isystem vendor/cmsis -isystem vendor/device -isystem vendor/ll/inc
LDFLAGS := -mcpu=cortex-m0plus -mthumb -T$(LD) -specs=nano.specs -specs=nosys.specs \
           -Wl,--gc-sections -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments \
           -Wl,-Map=build/app.map

.PHONY: all flash disasm clean
all: build/app.elf

build/app.elf: $(OBJS) $(LD)
	$(CC) $(LDFLAGS) $(OBJS) -o $@

build/%.c.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.s.o: %.s Makefile
	@mkdir -p $(@D)
	$(CC) -mcpu=cortex-m0plus -mthumb -g -c $< -o $@

# Silence warnings in code that isn't ours
build/vendor/%: CFLAGS += -w

flash: build/app.elf
	$(PYOCD) flash -t $(TARGET) --pack $(PACK) $<

disasm: build/app.elf
	arm-none-eabi-objdump -d $<

clean:
	rm -rf build

-include $(OBJS:.o=.d)
