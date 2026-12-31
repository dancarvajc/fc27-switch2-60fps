# SPDX-License-Identifier: GPL-2.0-only
DEVKITPRO ?= /opt/devkitpro
PYTHON ?= python3
VERSION := 1.0.0
TITLE_ID := 0400CE0025D42000
MOD := FC27-60fps
PREFIX := $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-
ARCH := -mcpu=cortex-a78c+crypto -fPIC -ffixed-x18
CFLAGS := $(ARCH) -std=gnu11 -O2 -Wall -Wextra -Werror -fvisibility=hidden -ffunction-sections \
    -fno-stack-protector -ffreestanding -fno-tree-loop-distribute-patterns
MOD_PATH := switch/seedswap/mods/$(TITLE_ID)/$(MOD)
ZIP := dist/$(MOD)-$(VERSION).zip
OBJECTS := build/crt0.o $(patsubst source/%.c,build/%.o,$(wildcard source/*.c))

all: build/subsdk9

build/crt0.o: source/crt0.s
	mkdir -p $(@D)
	$(PREFIX)gcc $(ARCH) -c $< -o $@

build/%.o: source/%.c $(wildcard source/*.h)
	mkdir -p $(@D)
	$(PREFIX)gcc $(CFLAGS) -c $< -o $@

build/module.elf: $(OBJECTS) tools/module.ld
	$(PREFIX)gcc $(ARCH) -nostdlib -nostartfiles -shared -Wl,-T,tools/module.ld -Wl,--gc-sections \
	    -Wl,-z,text -Wl,--build-id=sha1 -Wl,--hash-style=sysv -Wl,-init=moduleInit $(filter %.o,$^) -o $@

build/subsdk9: build/module.elf tools/nso_plain.py
	$(DEVKITPRO)/tools/bin/elf2nso $< build/module.nso
	$(PYTHON) tools/nso_plain.py build/module.nso $@

package: build/subsdk9
	rm -rf dist
	mkdir -p dist/sd/$(MOD_PATH)/exefs
	cp build/subsdk9 dist/sd/$(MOD_PATH)/exefs/subsdk9
	cp LICENSE dist/sd/$(MOD_PATH)/LICENSE.txt
	cd dist/sd && zip -qrX ../$(notdir $(ZIP)) switch
	rm -rf dist/sd

clean:
	rm -rf build dist

.PHONY: all package clean
