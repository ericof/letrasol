# LETRASOL. Run `make` for the list of commands.
# To change a setting for good, write it in local.mk (not committed), for example:
#   MSXGL = $(HOME)/src/MSXgl
-include local.mk

MSXGL   ?= ../MSXgl
MACHINE ?= C-BIOS_MSX2
ROM     := emul/rom/letrasol.rom

# The wrapper made by `make setup`: it points MSXgl at the right tools.
NODE    ?= $(HOME)/.msxgl-tools/node

ifeq ($(shell uname -s),Darwin)
  OPENMSX ?= $(firstword $(shell command -v openmsx) /Applications/openMSX.app/Contents/MacOS/openmsx)
else
  OPENMSX ?= openmsx
endif

# Python: uv creates .venv from pyproject.toml and uv.lock, and keeps it in sync.
VENV_FOLDER  := .venv
PYTHON       ?= uv run --quiet python
RUFF         ?= uvx ruff@latest
# What `make format` and `make lint` look at.
PYTHON_FILES := tools tests docs/conf.py
# The game's version.
VERSION      := $(shell cat version.txt)
# Cuts releases. Pinned: 2.x is in alpha.
REPOPLONE    ?= uvx repoplone@2.0.0a5

.DEFAULT_GOAL := help

# Add help text after each target name starting with '\#\#'
# -h: with a local.mk there are two files, and grep would print their names.
.PHONY: help
help: ## This help message
	@grep -hE '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) | sort | awk 'BEGIN {FS = ":.*?## "}; {printf "\033[36m%-30s\033[0m %s\n", $$1, $$2}'

############################################
# Environment
############################################
$(VENV_FOLDER):
	@command -v uv >/dev/null || { \
	  echo "uv not found. See https://docs.astral.sh/uv/getting-started/installation/"; exit 1; }
	uv sync

.PHONY: install
install: $(VENV_FOLDER) ## Create the Python virtual environment

.PHONY: setup
setup: msxgl install ## Prepare MSXgl and Python for this computer (once)
	@sh scripts/setup-msxgl.sh "$(MSXGL)"

.PHONY: msxgl
msxgl:
	@test -f "$(MSXGL)/engine/script/js/build.js" || { \
	  echo "MSXgl not found in '$(MSXGL)'. Clone it there, or set MSXGL in local.mk."; \
	  echo "  git clone https://github.com/aoineko-fr/MSXgl \"$(MSXGL)\""; exit 1; }

.PHONY: clean
clean: ## Remove everything the build makes, except gen/
	rm -rf out emul letrasol_rawdef.h docs/_build docs/_generated msx1/out msx1/emul

.PHONY: clean-venv
clean-venv: ## Remove the Python virtual environment and caches
	rm -rf $(VENV_FOLDER) .pytest_cache .ruff_cache

############################################
# Game
############################################
.PHONY: assets
assets: $(VENV_FOLDER) ## Rebuild gen/ and msx1/gen/ from the artwork, texts and word lists
	@$(PYTHON) tools/build_assets.py
	@$(PYTHON) tools/build_msx1.py

.PHONY: build
build: msxgl assets ## Build the ROM
	@test -x "$(NODE)" || { echo "Run 'make setup' first."; exit 1; }
	"$(NODE)" "$(MSXGL)/engine/script/js/build.js"
	@$(PYTHON) tools/check_rom.py out/letrasol.map $(ROM)

.PHONY: rebuild
rebuild: clean build ## Build the ROM from scratch

.PHONY: run
run: build ## Build, then play in openMSX (MACHINE=... for another MSX2)
	"$(OPENMSX)" -machine $(MACHINE) -carta $(ROM) -romtype ascii8

# The MSX1 version has a Makefile of its own. MACHINE is passed on only when it
# is given on the command line: the default above is an MSX2.
MSX1_MACHINE := $(if $(filter command line,$(origin MACHINE)),MACHINE=$(MACHINE))

.PHONY: msx1-build
msx1-build: msxgl assets ## Build the MSX1 version's disk, as a folder
	@$(MAKE) --no-print-directory -C msx1 build MSXGL="$(abspath $(MSXGL))" NODE="$(NODE)"

.PHONY: msx1-run
msx1-run: msxgl assets ## Build the MSX1 version, then play in openMSX (MACHINE=... for another MSX1)
	@$(MAKE) --no-print-directory -C msx1 run MSXGL="$(abspath $(MSXGL))" NODE="$(NODE)" $(MSX1_MACHINE)

.PHONY: version
version: ## Print the game's version
	@echo $(VERSION)

.PHONY: release
release: ## Cut a release: version, gen/, changelog, commit and tag (ARGS=--dry-run to rehearse)
	$(REPOPLONE) release $(ARGS)

.PHONY: design
design: $(VENV_FOLDER) ## Redraw the mock-ups in docs/design
	@$(PYTHON) tools/art.py
	@$(PYTHON) tools/art_msx1.py

.PHONY: screenshots
screenshots: build ## Play the ROM in openMSX and retake the pictures in docs/_static/screens
	@$(PYTHON) tools/screenshots.py "$(OPENMSX)" out/letrasol.map $(ROM)

.PHONY: msx1-screenshots
msx1-screenshots: msx1-build ## The same for the MSX1 version (needs the BIOS files of a Gradiente Expert DD Plus)
	@$(PYTHON) tools/screenshots.py "$(OPENMSX)" msx1/out/letrasol.map msx1/emul/letrasol.dsk

############################################
# Documentation
############################################
DOCS_DIR      := docs
DOCS_BUILDDIR := docs/_build
# Sphinx, from the docs dependency group.
SPHINX        := uv run --quiet --group docs

.PHONY: docs
docs: $(VENV_FOLDER) ## Build the documentation site in docs/_build/html (warnings are errors)
	@$(SPHINX) sphinx-build -W --keep-going -b html $(DOCS_DIR) $(DOCS_BUILDDIR)/html

.PHONY: docs-live
docs-live: $(VENV_FOLDER) ## Rebuild the documentation on each change, with live reload in the browser
	@$(SPHINX) sphinx-autobuild --port 8050 -b html $(DOCS_DIR) $(DOCS_BUILDDIR)/html

.PHONY: docs-linkcheck
docs-linkcheck: $(VENV_FOLDER) ## Check that the documentation's links resolve
	@$(SPHINX) sphinx-build -b linkcheck $(DOCS_DIR) $(DOCS_BUILDDIR)/linkcheck

############################################
# QA
############################################
.PHONY: format
format: ## Sort the imports and format the Python code
	@$(RUFF) check --select I --fix $(PYTHON_FILES)
	@$(RUFF) format $(PYTHON_FILES)

.PHONY: lint
lint: ## Check the Python code, and fix what can be fixed
	@$(RUFF) check --fix $(PYTHON_FILES)

.PHONY: test
test: $(VENV_FOLDER) ## Test the rules, the word lists and the tools on this computer
	@$(PYTHON) -m pytest -q

.PHONY: check
check: test ## Test, and confirm that gen/ and msx1/gen/ are up to date
	@$(PYTHON) tools/build_assets.py --check
	@$(PYTHON) tools/build_msx1.py --check
