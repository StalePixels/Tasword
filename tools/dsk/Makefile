# The disassembly of Tasword +3 and Tas-Spell +3 from the WoS disk images.
#
#   make        unpack both disks' zips from disks/ into build/dsk/disks/,
#               extract the +3DOS files of each side into
#               build/dsk/<disk>-<side>/, list the BASIC programs into
#               disasm/basic/, build the memory images, trace the code, and
#               write the control files and disassemblies into disasm/:
#               tasword.ctl, tasword.skool, tasspell.ctl, tasspell.skool
#   make html   also the browsable SkoolKit HTML, build/dsk/html/
#   make clean  remove build/dsk/ except the SkoolKit install
#
# disasm/ is tracked: it is what this build makes from the disk images in
# disks/, the entry point lists (*.entries) and the maps of labels, titles
# and block kinds (*.map). Everything else here writes to build/. Python
# that reads disk data runs with -I.
#
# SkoolKit is installed from PyPI into build/dsk/venv at SKOOLKIT_VERSION.

ROOT     := ../..
DISKS    := $(ROOT)/disks
TW_ZIP   := $(DISKS)/TaswordPlusThree.dsk.zip
TS_ZIP   := $(DISKS)/Tas-SpellPlusThree.dsk.zip
OUT      := $(ROOT)/build/dsk
DIS      := $(ROOT)/disasm
VENV     := $(OUT)/venv
VPY      := $(VENV)/bin/python
PY       := $(VPY) -I
SKOOLKIT_VERSION := 10.2
PYTHON   ?= python3
PYI      := $(PYTHON) -I

# Disassembly ranges (hex): from the lowest loaded byte to the top of memory.
TW_RANGE := 62D4 10000
TS_RANGE := 9C00 10000

all: $(DIS)/tasword.skool $(DIS)/tasspell.skool $(OUT)/basic.done

$(VPY):
	$(PYTHON) -m venv $(VENV)
	$(VENV)/bin/pip install -q --disable-pip-version-check skoolkit==$(SKOOLKIT_VERSION)

$(OUT)/disks/tasword.done: $(TW_ZIP)
	mkdir -p $(OUT)/disks/tasword
	unzip -o -q -j $(TW_ZIP) -d $(OUT)/disks/tasword
	touch $@

$(OUT)/disks/tasspell.done: $(TS_ZIP)
	mkdir -p $(OUT)/disks/tasspell
	unzip -o -q -j $(TS_ZIP) -d $(OUT)/disks/tasspell
	touch $@

$(OUT)/tasword-a/files.txt: $(OUT)/disks/tasword.done dskfiles.py
	$(PYI) dskfiles.py "$(OUT)/disks/tasword/TasWord Plus Three - Side A.dsk" $(OUT)/tasword-a

$(OUT)/tasword-b/files.txt: $(OUT)/disks/tasword.done dskfiles.py
	$(PYI) dskfiles.py "$(OUT)/disks/tasword/TasWord Plus Three - Side B.dsk" $(OUT)/tasword-b

$(OUT)/tasspell-a/files.txt: $(OUT)/disks/tasspell.done dskfiles.py
	$(PYI) dskfiles.py "$(OUT)/disks/tasspell/TasSpell Plus 3 - Side A.dsk" $(OUT)/tasspell-a

$(OUT)/tasspell-b/files.txt: $(OUT)/disks/tasspell.done dskfiles.py
	$(PYI) dskfiles.py "$(OUT)/disks/tasspell/TasSpell Plus 3 - Side B.dsk" $(OUT)/tasspell-b

FILES := $(OUT)/tasword-a/files.txt $(OUT)/tasword-b/files.txt \
         $(OUT)/tasspell-a/files.txt $(OUT)/tasspell-b/files.txt

$(OUT)/basic.done: $(FILES) basic.py
	mkdir -p $(DIS)/basic
	for d in tasword-a tasword-b tasspell-a tasspell-b; do \
	  awk -F'\t' '$$3 == "program" && $$4 > 0 { print $$7 }' $(OUT)/$$d/files.txt | \
	  while read f; do \
	    $(PYI) basic.py $(OUT)/$$d/$$f $(DIS)/basic/$$d-$${f%.bin}.txt || exit 1; \
	  done; \
	done
	touch $@

$(OUT)/tasword.img: $(OUT)/tasword-a/files.txt image.py
	$(PYI) image.py tasword $(OUT)/tasword-a $@

$(OUT)/tasspell.img: $(OUT)/tasspell-a/files.txt image.py
	$(PYI) image.py tasspell $(OUT)/tasspell-a $@

$(OUT)/%.codemap: $(OUT)/%.img %.entries codemap.py $(VPY)
	$(PY) codemap.py $(OUT)/$*.img $*.entries $@

$(DIS)/tasword.ctl: $(OUT)/tasword.codemap tasword.map mkctl.py
	mkdir -p $(DIS)
	$(PYI) mkctl.py $< tasword.map $(TW_RANGE) $@

$(DIS)/tasspell.ctl: $(OUT)/tasspell.codemap tasspell.map mkctl.py
	mkdir -p $(DIS)
	$(PYI) mkctl.py $< tasspell.map $(TS_RANGE) $@

$(DIS)/%.skool: $(DIS)/%.ctl $(OUT)/%.img
	$(VENV)/bin/sna2skool.py -H -o 0 -c $(DIS)/$*.ctl $(OUT)/$*.img > $@

html: $(DIS)/tasword.skool $(DIS)/tasspell.skool
	$(VENV)/bin/skool2html.py -H -c "Game/Game=Tasword +3" -d $(OUT)/html $(DIS)/tasword.skool
	$(VENV)/bin/skool2html.py -H -c "Game/Game=Tas-Spell +3" -d $(OUT)/html $(DIS)/tasspell.skool

clean:
	rm -rf $(OUT)/disks $(OUT)/tasword-? $(OUT)/tasspell-? $(OUT)/basic.done \
	  $(OUT)/html $(OUT)/tasword.* $(OUT)/tasspell.*

.PHONY: all html clean
