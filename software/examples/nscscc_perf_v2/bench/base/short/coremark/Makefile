CROSS_COMPILE ?= loongarch32r-linux-gnusf-
MODE ?= fpga
SCALE ?= FULL

CFLAGS = $(EXTRA_CFLAGS) -static -nostdlib -O2 -fno-pic -fno-builtin -G0 -mabi=ilp32s -march=loongarch32r
CFLAGS += $(if $(filter simu,$(MODE)),-DFULL_ROUNDS=1u,) -DITERATIONS=300
INCLUDES = -I. -I../../../../include

OBJS = core_list_join.o core_main.o core_matrix.o core_portme.o core_state.o core_util.o coremark_main.o

all: coremark.a

coremark.a: $(OBJS)
	$(CROSS_COMPILE)ar -cr $@ $^

%.o: %.c
	$(CROSS_COMPILE)gcc $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f *.o *.a
