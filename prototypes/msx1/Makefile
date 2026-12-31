# Effects test for the MSX1 version. Needs `make setup` run once in the main folder.
-include ../../local.mk

MSXGL   ?= ../../../MSXgl
NODE    ?= $(HOME)/.msxgl-tools/node
MACHINE ?= C-BIOS_MSX1
ifeq ($(shell uname -s),Darwin)
  OPENMSX ?= $(firstword $(shell command -v openmsx) /Applications/openMSX.app/Contents/MacOS/openmsx)
else
  OPENMSX ?= openmsx
endif
ifneq ($(shell command -v uv),)
  PYTHON ?= uv run --quiet python
else
  PYTHON ?= python3
endif

.DEFAULT_GOAL := help
.PHONY: help build run disk rundisk clean

help: ## Show this list
	@awk -F ':.*## ' '/^[a-z]+:.*## / { printf "  make %-8s %s\n", $$1, $$2 }' $(MAKEFILE_LIST)

build: clean ## Build the cartridge version
	@$(PYTHON) export.py
	"$(NODE)" "$(MSXGL)/engine/script/js/build.js"

run: build ## Build, then run it on an MSX1
	"$(OPENMSX)" -machine $(MACHINE) -cart emul/rom/msx1test.rom

disk: clean ## Build the MSX-DOS version, as a folder
	@$(PYTHON) export.py
	-TARGET=DOS1 "$(NODE)" "$(MSXGL)/engine/script/js/build.js"
	@test -f emul/dos1/msx1test.com && echo "Disk folder: emul/dos1"

rundisk: disk ## Build, then run the disk version (MACHINE=... with a disk drive)
	"$(OPENMSX)" -machine $(MACHINE) -diska emul/dos1

clean: ## Remove what the build makes
	rm -rf out emul gen
