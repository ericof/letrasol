# The MSX1 version. Needs `make setup` run once in the main folder.
-include ../local.mk

MSXGL   ?= ../../MSXgl
NODE    ?= $(HOME)/.msxgl-tools/node
# An MSX1 with 64 KB of RAM and a disk drive. openMSX needs its BIOS files:
# C-BIOS cannot read disks.
MACHINE ?= Gradiente_Expert_DD_Plus
DISK    := emul/disk
IMAGE   := emul/letrasol.dsk
# On Linux, the assembler is the one that MSXgl includes.
ASM     := PATH="$$PATH:$(abspath $(MSXGL))/tools/sdcc/bin"
ifeq ($(shell uname -s),Darwin)
  OPENMSX ?= $(firstword $(shell command -v openmsx) /Applications/openMSX.app/Contents/MacOS/openmsx)
else
  OPENMSX ?= openmsx
endif

.DEFAULT_GOAL := help

.PHONY: help
help: ## Show this list
	@awk -F ':.*## ' '/^[a-z]+:.*## / { printf "  make %-8s %s\n", $$1, $$2 }' $(MAKEFILE_LIST)

.PHONY: build
build: clean ## Build the disk, as a folder and as an image
	@test -x "$(NODE)" || { echo "Run 'make setup' in the main folder first."; exit 1; }
	"$(NODE)" "$(MSXGL)/engine/script/js/build.js"
	@$(ASM) sdasz80 -los out/loader.rel boot/loader.asm
	@$(ASM) sdldz80 -nmi out/loader.ihx out/loader.rel
	@cd .. && uv run --quiet python tools/pack_msx1.py msx1/out/loader.ihx msx1/out/letrasol.com msx1/$(DISK) msx1/$(IMAGE)
	@rm -rf emul/dos1
	@cd .. && uv run --quiet python tools/check_msx1.py msx1/out/letrasol.map msx1/$(DISK)

.PHONY: run
run: build ## Build, then play in openMSX (MACHINE=... for another MSX1)
	"$(OPENMSX)" -machine $(MACHINE) -diska $(DISK)

.PHONY: clean
clean: ## Remove what the build makes, except gen/
	rm -rf out emul
