# The MSX1 version. Needs `make setup` run once in the main folder.
-include ../local.mk

MSXGL   ?= ../../MSXgl
NODE    ?= $(HOME)/.msxgl-tools/node
# An MSX1 with 64 KB of RAM and a disk drive. openMSX needs its BIOS files:
# C-BIOS cannot read disks.
MACHINE ?= Gradiente_Expert_DD_Plus
DISK    := emul/dos1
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
build: clean ## Build the disk, as a folder
	@test -x "$(NODE)" || { echo "Run 'make setup' in the main folder first."; exit 1; }
	"$(NODE)" "$(MSXGL)/engine/script/js/build.js"
	@cd .. && uv run --quiet python tools/check_msx1.py msx1/out/letrasol.map msx1/$(DISK)

.PHONY: run
run: build ## Build, then play in openMSX (MACHINE=... for another MSX1)
	"$(OPENMSX)" -machine $(MACHINE) -diska $(DISK)

.PHONY: clean
clean: ## Remove what the build makes, except gen/
	rm -rf out emul
