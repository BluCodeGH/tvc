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

$(BUILDDIR)/%.o: %.S Makefile
	mkdir -p $(shell dirname $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPENDS)
