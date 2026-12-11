# The test drivers, into build/twcap: TWCAP.DRV, the capture printer driver
# (twcap.asm), and TWHOG.DRV, which holds RAM pages (mkhog.py).
Z88DK_IMAGE ?= z88dk/z88dk:latest
OUT := ../../build/twcap

all: $(OUT)/TWCAP.DRV $(OUT)/TWHOG.DRV

$(OUT)/TWHOG.DRV: mkhog.py
	mkdir -p $(OUT)
	python3 -I mkhog.py $@

$(OUT)/TWCAP.DRV: twcap.asm
	mkdir -p $(OUT)
	docker run --rm --user $(shell id -u):$(shell id -g) -v $(CURDIR):$(CURDIR) -w $(CURDIR) \
		$(Z88DK_IMAGE) z88dk-z80asm -b -o=twcap.bin twcap.asm
	mv twcap.bin $@
	rm -f twcap.o

clean:
	rm -f $(OUT)/TWCAP.DRV $(OUT)/TWHOG.DRV twcap.bin twcap.o
