AS ?= as
LD ?= ld
PYTHON ?= python3
.PHONY: all clean test
all: dist/SHIPS.COM dist/BISMARCK.COM
build/ships.o: src/ships.S $(wildcard src/*.inc)
	mkdir -p build
	$(AS) --32 -o $@ $<
dist/SHIPS.COM: build/ships.o
	mkdir -p dist
	$(LD) -m elf_i386 -Ttext 0x100 --oformat binary -o $@ $<
test: all
	$(PYTHON) tests/check_8086.py build/ships.o dist/SHIPS.COM
	$(PYTHON) tests/check_command.py
build/bismarck.o: src/bismarck.S $(wildcard src/command*.inc) src/campaign-sfx.inc src/speaker-effects.inc src/cga-rows.inc src/angle64.inc
	mkdir -p build
	$(AS) --32 -o $@ $<
dist/BISMARCK.COM: build/bismarck.o
	mkdir -p dist
	$(LD) -m elf_i386 -Ttext 0x100 --oformat binary -o $@ $<
generate-command:
	mkdir -p build
	node tools/generate-command.mjs
clean:
	rm -rf build dist/SHIPS.COM dist/BISMARCK.COM
