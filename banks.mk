# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

SP_TYPE := dotn
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := ed boot files prt spell spell2
SP_BANK_ed := 16
SP_BANK_boot := 17
SP_BANK_files := 18
SP_BANK_prt := 19
SP_BANK_spell := 20
SP_BANK_spell2 := 21
SP_PAGE_NAMES := 

# The dot command's page table covers every page up to the highest page of a bank or page.
SP_PRAGMAS := -pragma-define:DOTN_LAST_PAGE=43

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_ed := 
SP_ASSETS_boot := 
SP_ASSETS_files := 
SP_ASSETS_prt := 
SP_ASSETS_spell := 
SP_ASSETS_spell2 := 

# A bank is compiled only when its .lst names at least one file.
SP_BANK_OBJS :=

# Bank ed: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(shell cat src/ed/ed.lst)),$(TMP_DIR)/bank_ed.o)
$(TMP_DIR)/bank_ed.o: $(call sp_lst_files,src/ed/ed.lst) $(SP_ASSETS_ed) $(DEPS) | dirs
	$(SAY) "  CC    bank ed (src/ed/ed.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		@src/ed/ed.lst -o$@

# Bank boot: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(shell cat src/boot/boot.lst)),$(TMP_DIR)/bank_boot.o)
$(TMP_DIR)/bank_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    bank boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		@src/boot/boot.lst -o$@

# Bank files: 16K bank 18, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(shell cat src/files/files.lst)),$(TMP_DIR)/bank_files.o)
$(TMP_DIR)/bank_files.o: $(call sp_lst_files,src/files/files.lst) $(SP_ASSETS_files) $(DEPS) | dirs
	$(SAY) "  CC    bank files (src/files/files.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18 --constsegBANK_18 \
		--datasegBANK_18 --bsssegBANK_18 \
		@src/files/files.lst -o$@

# Bank prt: 16K bank 19, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(shell cat src/prt/prt.lst)),$(TMP_DIR)/bank_prt.o)
$(TMP_DIR)/bank_prt.o: $(call sp_lst_files,src/prt/prt.lst) $(SP_ASSETS_prt) $(DEPS) | dirs
	$(SAY) "  CC    bank prt (src/prt/prt.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_19 --constsegBANK_19 \
		--datasegBANK_19 --bsssegBANK_19 \
		@src/prt/prt.lst -o$@

# Bank spell: 16K bank 20, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(shell cat src/spell/spell.lst)),$(TMP_DIR)/bank_spell.o)
$(TMP_DIR)/bank_spell.o: $(call sp_lst_files,src/spell/spell.lst) $(SP_ASSETS_spell) $(DEPS) | dirs
	$(SAY) "  CC    bank spell (src/spell/spell.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20 --constsegBANK_20 \
		--datasegBANK_20 --bsssegBANK_20 \
		@src/spell/spell.lst -o$@

# Bank spell2: 16K bank 21, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(shell cat src/spell2/spell2.lst)),$(TMP_DIR)/bank_spell2.o)
$(TMP_DIR)/bank_spell2.o: $(call sp_lst_files,src/spell2/spell2.lst) $(SP_ASSETS_spell2) $(DEPS) | dirs
	$(SAY) "  CC    bank spell2 (src/spell2/spell2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_21 --constsegBANK_21 \
		--datasegBANK_21 --bsssegBANK_21 \
		@src/spell2/spell2.lst -o$@
