CC=arm-none-eabi-gcc
OBJCOPY=arm-none-eabi-objcopy
WARNINGS=-Wall -Wextra -Wpedantic -Wno-unused-const-variable
CFLAGS=-mcpu=cortex-m33 -mthumb -nostdlib -MMD -MP -g3 -O2 $(WARNINGS) -ffreestanding $(shell cat compile_flags.txt)

LINKER_FILE=linker_script.ld
LDFLAGS=-T $(LINKER_FILE) -lgcc

EXECUTABLE = altimeter

BUILDDIR = build
SOURCES = $(shell find . -name "*.c") $(shell find . -name "*.s")
OBJECTS := $(patsubst %.c, $(BUILDDIR)/%.o, $(patsubst %.s, $(BUILDDIR)/%.o, $(SOURCES)))
DEPENDS := $(patsubst %.c, $(BUILDDIR)/%.d, $(patsubst %.s, $(BUILDDIR)/%.d, $(SOURCES)))

OPENOCD = /opt/stm32cubeide/plugins/com.st.stm32cube.ide.mcu.externaltools.openocd.linux64_2.4.100.202501161620/tools/bin/openocd
OPENOCDPATH = /opt/stm32cubeide/plugins/com.st.stm32cube.ide.mcu.debug.openocd_2.3.100.202501240831/resources/openocd/st_scripts

build: $(BUILDDIR)/$(EXECUTABLE).elf

flash: $(BUILDDIR)/$(EXECUTABLE).elf
	$(OPENOCD) -s $(OPENOCDPATH) -f interface/stlink-dap.cfg -f target/stm32h5x.cfg -c "program $< verify reset exit"

debug: $(BUILDDIR)/$(EXECUTABLE).elf
	$(OPENOCD) -s $(OPENOCDPATH) -f interface/stlink-dap.cfg -f target/stm32h5x.cfg -c "program $< verify reset" & gdb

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

$(BUILDDIR)/%.o: %.s Makefile
	mkdir -p $(shell dirname $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPENDS)
