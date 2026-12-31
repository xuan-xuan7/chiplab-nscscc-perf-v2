CROSS_COMPILE ?= loongarch32r-linux-gnusf-
MODE ?= fpga
SCALE ?= FULL

CFLAGS = $(EXTRA_CFLAGS) -static -nostdlib -O2 -fno-pic -fno-builtin -G0 -mabi=ilp32s -march=loongarch32r
CFLAGS += -DSCALE_$(SCALE) -DBZ_NO_STDIO
INCLUDES = -I. -I../../../../include -I../../../../include/long_inc

OBJS = blocksort.o bzip2_main.o bzlib.o compress.o crctable.o decompress.o huffman.o randtable.o

all: bzip2.a

bzip2.a: $(OBJS)
	$(CROSS_COMPILE)ar -cr $@ $^

%.o: %.c
	$(CROSS_COMPILE)gcc $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f *.o *.a
