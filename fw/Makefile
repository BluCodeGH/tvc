CC=arm-none-eabi-gcc
WARNINGS=-Wall -Wextra -Wpedantic -Wno-unused-const-variable
CFLAGS=-mcpu=cortex-m33 -mthumb -nostdlib -MMD -MP -g $(WARNINGS) -ffreestanding

LINKER_FILE=linker_script.ld
LDFLAGS=-T $(LINKER_FILE)

EXECUTABLE = blink

SOURCES = $(wildcard *.c **/*.c) $(wildcard *.S **/*.S)
OBJECTS := $(patsubst %.c, %.o, $(patsubst %.S, %.o, $(SOURCES)))
DEPENDS := $(patsubst %.c, %.d, $(patsubst %.S, %.d, $(SOURCES)))

PROGRAMMER = openocd
PROGRAMMER_FLAGS = -f interface/stlink.cfg -f target/stm32h5x.cfg

build: $(EXECUTABLE).elf

flash: $(EXECUTABLE).elf
	$(PROGRAMMER) $(PROGRAMMER_FLAGS) -c "program $(BINARY) verify reset exit"

.PHONY: clean
clean:
	rm -f $(OBJECTS) $(DEPENDS) $(EXECUTABLE).elf

%.elf: $(OBJECTS) $(LINKER_FILE)
	$(CC) $(CFLAGS) $(filter-out %.ld, $^) -o $@ $(LDFLAGS)

%.o: %.c Makefile
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.S Makefile
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPENDS)
