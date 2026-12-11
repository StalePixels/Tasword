# Makefile for TASWORD. This file is yours to edit; sp.py never changes it.
# sp.py keeps banks.mk: the framework's path and the banks with their build rules.
# gitinit2gameshit 0.1.1: the framework version of this project (tools/sp_upgrade.py).

NAME := TASWORD
BUILD_DIR := build

# Each build type, debug or release, has its own folder in build/, with its
# objects and the link's files in tmp/. A change of type never needs make clean:
# each type builds only what changed in its own folder. make release sets it.
BUILD_TYPE ?= debug
ifeq ($(filter debug release,$(BUILD_TYPE)),)
$(error BUILD_TYPE is debug or release, not $(BUILD_TYPE))
endif
OUT_DIR := $(BUILD_DIR)/$(BUILD_TYPE)
TMP_DIR := $(OUT_DIR)/tmp

# A file list and every file it names. Paths in a .lst are relative to the .lst.
# Defined before banks.mk: make expands a rule's prerequisites when it reads the rule.
sp_lst_files = $(1) $(addprefix $(dir $(1)),$(shell cat $(1)))

# A change to a header (the project's or the framework's), the pragmas or the build
# files compiles everything again. SP_LIB is set in banks.mk, so DEPS uses =, not :=.
DEPS = $(wildcard src/*.h src/*/*.h $(SP_LIB)/src/*/*.h) zpragma.inc banks.mk Makefile

# banks.mk has rules of its own, so name the default target first.
.DEFAULT_GOAL := all
include banks.mk

# Data taken from the original program (fonts, help, texts, Tas-Spell's texts
# and tables): tools/mkdata.py writes it from the files the disassembly build
# extracts from the disk images in disks/ (tools/dsk), and each bank's list names its file
# in build/gen/; Tas-Spell's banks include theirs.
DSK_A := build/dsk/tasword-a
DSK_TS := build/dsk/tasspell-a
DSK_FILES := $(DSK_A)/TC1.BIN.bin $(DSK_A)/TC2.BIN.bin $(DSK_A)/TASTABLE.BIN.bin \
	$(DSK_TS)/TASSPELL.BIN.bin $(DSK_TS)/TC4.BIN.bin
GEN := build/gen/boot_data.c build/gen/ed_data.c build/gen/files_data.c build/gen/prt_data.c \
	build/gen/spell1_data.c build/gen/spell2_data.c
GEN_LISTED := src/boot/../../build/gen/boot_data.c src/ed/../../build/gen/ed_data.c \
	src/files/../../build/gen/files_data.c src/prt/../../build/gen/prt_data.c

# Tas-Spell's dictionary, from side B, goes on the end of the dot command
# (sp.py dotn append): DICTION.ARY's length (4 bytes, low byte first),
# DICTION.ARY, then DICTION.INX. src/spell/dict.c reads it.
DSK_TB := build/dsk/tasspell-b
DSK_DICT := $(DSK_TB)/DICTION.ARY.bin $(DSK_TB)/DICTION.INX.bin
DICT_BIN := build/gen/dict.bin

$(DSK_FILES) $(DSK_DICT):
	$(MAKE) -C tools/dsk

$(DICT_BIN): $(DSK_DICT)
	$(SAY) "  GEN   $@"
	$(Q)mkdir -p $(dir $@)
	$(Q)python3 -I -c 'import sys; a = open(sys.argv[1], "rb").read(); \
		open(sys.argv[3], "wb").write(len(a).to_bytes(4, "little") + a + open(sys.argv[2], "rb").read())' $^ $@

build/gen/.done: tools/mkdata.py $(DSK_FILES)
	$(SAY) "  GEN   build/gen"
	$(Q)python3 -I tools/mkdata.py $(DSK_A) build/gen
	$(Q)touch $@

$(GEN) $(GEN_LISTED): build/gen/.done ;

# The CP437 tilemap font (font/cp437.txt, built by tools/font.py) as a C
# array for bank boot, which makes the tile definitions from it.
FONT_C := build/gen/font_data.c
$(FONT_C) src/boot/../../$(FONT_C): font/cp437.txt tools/font.py
	$(SAY) "  GEN   $(FONT_C)"
	$(Q)mkdir -p build/gen
	$(Q)python3 -I tools/font.py build font/cp437.txt build/gen/font.bin
	$(Q)python3 -I -c 'import sys; d = open(sys.argv[1], "rb").read(); \
		open(sys.argv[2], "w").write("#include <stdint.h>\nconst uint8_t gd_cp437[2048] = {\n" + \
		",\n".join(",".join("0x%02X" % b for b in d[i:i + 16]) for i in range(0, len(d), 16)) + "\n};\n")' \
		build/gen/font.bin $(FONT_C)

# z88dk runs in its Docker image. The project, and the framework when it is
# outside the project, are mounted at the same paths as on the host.
Z88DK_IMAGE ?= z88dk/z88dk:latest
SP_LIB_ABS := $(abspath $(SP_LIB))
SP_LIB_MOUNT := $(if $(filter $(CURDIR)/%,$(SP_LIB_ABS)),,-v $(SP_LIB_ABS):$(SP_LIB_ABS))
Z88DK_RUN = docker run --rm --user $(shell id -u):$(shell id -g) -e HOME=/tmp \
	-v $(CURDIR):$(CURDIR) $(SP_LIB_MOUNT) -w $(1) $(Z88DK_IMAGE)

# make prints one short line per step; make V=1 prints the full commands.
ifeq ($(V),1)
Q :=
SAY := @true
else
Q := @
SAY := @echo
endif

CC = $(call Z88DK_RUN,$(CURDIR)) zcc
# The release build sets the deeper register allocator search. That search makes
# compiling much slower.
OPT_FLAGS := $(if $(filter release,$(BUILD_TYPE)),--max-allocs-per-node200000)
# WORKAROUND(z88dk strncpy-regs): the plain form is no -D__DISABLE_BUILTIN_STRNCPY;
# zsdcc's inline strncpy swaps DE and BC between save and restore.
CFLAGS = +zxn -vn -startup=30 -clib=sdcc_iy -SO3 --opt-code-size $(OPT_FLAGS) \
	-I$(SP_LIB_ABS)/src -pragma-include:$(CURDIR)/zpragma.inc $(SP_PRAGMAS) -Ddotn -D__DISABLE_BUILTIN_STRNCPY

.PHONY: all release dirs clean
all: $(OUT_DIR)/$(NAME)

release:
	$(Q)$(MAKE) all BUILD_TYPE=release

dirs:
	$(Q)mkdir -p $(TMP_DIR)

$(TMP_DIR)/main.o: $(call sp_lst_files,src/main.lst) $(SP_ASSETS_main) $(DEPS) | dirs
	$(SAY) "  CC    main memory (src/main.lst)"
	$(Q)$(CC) $(CFLAGS) -c @src/main.lst -o$@

# appmake names a dot command from the first 8 characters of -o, in capitals,
# so the link runs inside TMP_DIR. Main memory ends below the stack (zpragma.inc).
$(TMP_DIR)/$(NAME): $(TMP_DIR)/main.o $(SP_BANK_OBJS)
	$(SAY) "  LINK  $@"
	$(Q)$(call Z88DK_RUN,$(abspath $(TMP_DIR))) zcc $(CFLAGS) -m main.o $(notdir $(SP_BANK_OBJS)) \
		-o$(NAME) -create-app -subtype=dotn -Cz"--fullsize --main-fence 0xBBD8"

$(OUT_DIR)/$(NAME): $(TMP_DIR)/$(NAME) $(DICT_BIN)
	$(SAY) "  DICT  $@"
	$(Q)python3 $(SP_LIB)/tools/sp.py dotn append $(TMP_DIR)/$(NAME) $(DICT_BIN) $@

# build/dsk holds the disassembly build (tools/dsk), which make clean keeps.
clean:
	rm -rf $(BUILD_DIR)/debug $(BUILD_DIR)/release $(BUILD_DIR)/gen zcc_opt.def

.DELETE_ON_ERROR:

# Tas-Spell's banks are each one source file that includes the others
# (src/spell/spell1.c, src/spell2/spell2.c) and its data from build/gen.
$(TMP_DIR)/bank_spell.o $(TMP_DIR)/bank_spell2.o: $(wildcard src/spell/*.c src/spell2/*.c) \
	build/gen/.done
