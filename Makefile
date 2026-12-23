CROSS_COMPILE ?= riscv64-unknown-elf-
CC := $(CROSS_COMPILE)gcc
LD := $(CROSS_COMPILE)ld
QEMU ?= qemu-system-riscv64

BUILD_DIR := build
TARGET := kernel
KERNEL_ELF := $(BUILD_DIR)/$(TARGET).elf

CFLAGS := -Wall -Wextra -Werror -O2 -g
CFLAGS += -ffreestanding -fno-builtin -fno-pie -fno-pic -nostdlib
CFLAGS += -march=rv64ima_zicsr -mabi=lp64 -mcmodel=medany
ASFLAGS := $(CFLAGS)
LDFLAGS := -nostdlib -T kernel.ld --gc-sections -z max-page-size=4096

ASM_SRCS := $(wildcard src/*.S)
C_SRCS := $(wildcard src/*.c)
OBJS := $(patsubst src/%.S,$(BUILD_DIR)/%.S.o,$(ASM_SRCS))
OBJS += $(patsubst src/%.c,$(BUILD_DIR)/%.c.o,$(C_SRCS))

QEMU_FLAGS := -machine virt -cpu rv64,sstc=on -bios none -m 128M -smp 1 -nographic
QEMU_FLAGS += -kernel $(KERNEL_ELF)
TIMEOUT ?= 5

.PHONY: all run clean

all: $(KERNEL_ELF)

$(KERNEL_ELF): $(OBJS) kernel.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(BUILD_DIR)/%.S.o: src/%.S | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/%.c.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

run: $(KERNEL_ELF)
	@timeout -s KILL $(TIMEOUT) $(QEMU) $(QEMU_FLAGS); status=$$?; \
	if [ $$status -eq 124 ]; then \
		echo "[rvos] QEMU stopped after $(TIMEOUT)s"; \
	elif [ $$status -ne 0 ]; then \
		exit $$status; \
	fi

clean:
	rm -rf $(BUILD_DIR)
