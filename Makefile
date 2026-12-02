LIBUSB ?= $(shell brew --prefix libusb 2>/dev/null)
CFLAGS ?= -O2 -Wall

mw5500-keepalive: mw5500_keepalive.c
	@test -n "$(LIBUSB)" || (echo "libusb not found. Run: brew install libusb"; exit 1)
	$(CC) $(CFLAGS) $< -I$(LIBUSB)/include/libusb-1.0 $(LIBUSB)/lib/libusb-1.0.a \
		-framework IOKit -framework CoreFoundation -framework Security -o $@

clean:
	rm -f mw5500-keepalive

.PHONY: clean
