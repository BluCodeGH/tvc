CC=arm-none-eabi-gcc
OBJCOPY=arm-none-eabi-objcopy
WARNINGS=-Wall -Wextra -Wpedantic -Wno-unused-const-variable
#INCLUDES=-DSTM32H523xx \
#		 -ICMSIS/Device/ST/STM32H5xx/Include \
#		 -ICMSIS/Include
CFLAGS=-mcpu=cortex-m33 -mthumb -nostdlib -MMD -MP -g $(WARNINGS) -ffreestanding $(shell cat compile_flags.txt)

LINKER_FILE=linker_script.ld
LDFLAGS=-T $(LINKER_FILE) -lgcc

EXECUTABLE = altimeter

BUILDDIR = build
SOURCES = $(shell find . -name "*.c") $(shell find . -name "*.S")
OBJECTS := $(patsubst %.c, $(BUILDDIR)/%.o, $(patsubst %.S, $(BUILDDIR)/%.o, $(SOURCES)))
DEPENDS := $(patsubst %.c, $(BUILDDIR)/%.d, $(patsubst %.S, $(BUILDDIR)/%.d, $(SOURCES)))

build: $(BUILDDIR)/$(EXECUTABLE).bin

flash: $(BUILDDIR)/$(EXECUTABLE).bin
	st-flash write $< 0x08000000

.PHONY: clean
clean:
	rm -f $(OBJECTS) $(DEPENDS) $(BUILDDIR)/$(EXECUTABLE).elf

%.bin: %.elf Makefile
	$(OBJCOPY) -O binary $< $@

%.elf: $(OBJECTS) $(LINKER_FILE)
	$(CC) $(CFLAGS) $(filter-out %.ld, $^) -o $@ $(LDFLAGS)

$(BUILDDIR)/%.o: %.c Makefile
	mkdir -p $(shell dirname $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR)/%.o: %.S Makefile
	mkdir -p $(shell dirname $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPENDS)
