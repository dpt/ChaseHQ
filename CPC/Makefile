# Makefile for the Amstrad CPC Chase H.Q. disassembly
#

GAME=ChaseHQ-CPC
BUILD?=build
OPTIONS=--hex
PYTHON?=python3
URL=https://ftp.nvg.ntnu.no/pub/cpc/games/arcade/chasehq.zip
ZIP=$(BUILD)/chasehq.zip

STAGES=stage-2 stage-3 stage-4 stage-5
OVERLAYS=$(STAGES) end-screen speech
PARTS=main $(OVERLAYS)

# "main" is the 64K memory image with stage 1 loaded.
SKOOL=$(GAME).skool
SKOOLS=$(SKOOL) $(OVERLAYS:%=$(GAME)-%.skool)
ASMS=$(SKOOLS:%.skool=$(BUILD)/%.asm)
CTLS=$(SKOOLS:.skool=.ctl)
BINS=$(PARTS:%=$(BUILD)/%.bin)
REF=$(GAME).ref

.PHONY: usage
usage:
	@echo "Chase H.Q. (Amstrad CPC) disassembly Makefile"
	@echo ""
	@echo "Supported targets:"
	@echo "  usage\t\tShow this help"
	@echo "  all\t\tBuild everything and check it"
	@echo "  pristine\tFetch the game's disc image and extract the memory images from it"
	@echo "  skool\t\tBuild the skool files from the control files and images"
	@echo "  disasm\tBuild the HTML disassembly"
	@echo "  asm\t\tBuild the assembly listings"
	@echo "  check\t\tReassemble the skool files and compare them with the images"
	@echo "  ctl\t\tRebuild the control files (in BUILD) from the skool files"
	@echo "  commit\tCopy the rebuilt control files over the originals"
	@echo "  clean\t\tClean the build"
	@echo ""
	@echo "Environment variables:"
	@echo "  BUILD\t\tdirectory in which to build (default: build)"

.PHONY: all
all: check disasm asm

.PHONY: pristine
pristine: $(BUILD)/.extracted

$(ZIP):
	mkdir -p $(BUILD)
	curl -fL --retry 3 -o $@.tmp $(URL) && mv $@.tmp $@

$(BUILD)/.extracted: scripts/extract.py $(ZIP)
	$(PYTHON) scripts/extract.py $(ZIP) $(BUILD)
	touch $@

# As for the Spectrum version the skool files are the ones to edit. They are
# rebuilt when a control file changes, so run "make commit" first to keep edits.
.PHONY: skool
skool: $(SKOOLS)

$(SKOOL): $(GAME).ctl $(BUILD)/.extracted
	sna2skool.py $(OPTIONS) --org 0 --start 0x0300 --ctl $< $(BUILD)/main.bin > $@

$(GAME)-speech.skool: $(GAME)-speech.ctl $(BUILD)/.extracted
	sna2skool.py $(OPTIONS) --org 0x4000 --end 0x8000 --ctl $< $(BUILD)/speech.bin > $@

$(GAME)-%.skool: $(GAME)-%.ctl $(BUILD)/.extracted
	sna2skool.py $(OPTIONS) --org 0x59AB --end 0x79AB --ctl $< $(BUILD)/$*.bin > $@

.PHONY: disasm
disasm: $(SKOOLS) $(REF)
	skool2html.py $(OPTIONS) --asm-labels --search ../Speccy --output-dir $(BUILD) $(SKOOL) $(REF)

.PHONY: asm
asm: $(ASMS)

$(BUILD)/%.asm: %.skool
	skool2asm.py $(OPTIONS) --create-labels --no-warnings $< > $@

.PHONY: check
check: $(SKOOLS)
	@for p in $(PARTS); do \
	  s=$(GAME)-$$p.skool; skip=0; \
	  if [ $$p = main ]; then s=$(SKOOL); skip=768; fi; \
	  skool2bin.py --no-warnings $$s $(BUILD)/$$p.check || exit 1; \
	  tail -c +$$((skip + 1)) $(BUILD)/$$p.bin | cmp - $(BUILD)/$$p.check || exit 1; \
	  echo "$$p matches"; \
	done

.PHONY: ctl
ctl: $(SKOOLS)
	mkdir -p $(BUILD)
	for s in $(SKOOLS:.skool=); do skool2ctl.py $(OPTIONS) $$s.skool > $(BUILD)/$$s.ctl || exit 1; done

.PHONY: commit
commit: ctl
	for c in $(CTLS); do cp $(BUILD)/$$c $$c || exit 1; done

.PHONY: clean
clean:
	@echo 'Cleaning...'
	-rm -rf $(BUILD) $(SKOOLS)
