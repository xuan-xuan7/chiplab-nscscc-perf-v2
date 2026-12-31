CROSS_COMPILE ?= loongarch32r-linux-gnusf-
MODE ?= fpga
SCALE ?= FULL

CFLAGS = $(EXTRA_CFLAGS) -static -nostdlib -O2 -fno-pic -fno-builtin -G0 -mabi=ilp32s -march=loongarch32r
CFLAGS += -DSCALE_$(SCALE) -DTCC_TARGET_I386 -DONE_SOURCE=1 -DCONFIG_TCC_STATIC -DCONFIG_TCC_SEMLOCK=0 -DCONFIG_TCC_BACKTRACE=0 -DTCC_VERSION=\"0.9.27\" -DCONFIG_TCCDIR=\"/\"
INCLUDES = -I. -I../../../../include -I../../../../include/long_inc

OBJS = libtcc.o tcc_main.o

all: tcc.a

tcc.a: $(OBJS)
	$(CROSS_COMPILE)ar -cr $@ $^

%.o: %.c
	$(CROSS_COMPILE)gcc $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f *.o *.a
