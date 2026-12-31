CROSS_COMPILE ?= loongarch32r-linux-gnusf-
MODE ?= fpga
SCALE ?= FULL

CFLAGS = $(EXTRA_CFLAGS) -static -nostdlib -O2 -fno-pic -fno-builtin -G0 -mabi=ilp32s -march=loongarch32r
CFLAGS += $(if $(filter simu,$(MODE)),-DFULL_ROUNDS=1u,) 
INCLUDES = -I. -I../../../../include -I../../../../include/embench_support

OBJS = libhuffbench.o

all: huffbench.a

huffbench.a: $(OBJS)
	$(CROSS_COMPILE)ar -cr $@ $^

%.o: %.c
	$(CROSS_COMPILE)gcc $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f *.o *.a
