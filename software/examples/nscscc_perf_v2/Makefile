export CROSS_COMPILE ?= loongarch32r-linux-gnusf-
export MODE ?= fpga
export SCALE ?= FULL
export EXTRA_CFLAGS =
OBJDIR       = obj

COMMON_FLAGS = -static -nostdlib -O2 -fno-pic -fno-builtin -G0 -mabi=ilp32s -march=loongarch32r $(EXTRA_CFLAGS)
SHORT_INC    = -Iinclude -Iinclude/embench_support
LONG_INC     = -Iinclude -Iinclude/long_inc

BASE_SHORT_BENCHES = nsichneu slre huffbench json_parser coremark bigint chacha20 stream rbtree lz
BASE_LONG_BENCHES  = sqlite tcc bzip2 picosat
EXT_SHORT_BENCHES  = gemm ntt stencil cholesky
EXT_LONG_BENCHES   = libtommath kissfft
SHORT_BENCHES      = $(BASE_SHORT_BENCHES) $(EXT_SHORT_BENCHES)
LONG_BENCHES       = $(BASE_LONG_BENCHES) $(EXT_LONG_BENCHES)
BASE_BENCHES       = $(BASE_SHORT_BENCHES) $(BASE_LONG_BENCHES)
EXT_BENCHES        = $(EXT_SHORT_BENCHES) $(EXT_LONG_BENCHES)
ALL_BENCHES        = $(BASE_BENCHES) $(EXT_BENCHES)

.PHONY: all short long base ext base_short base_long ext_short ext_long allbench clean reset help $(ALL_BENCHES)

all: base ext

base: base_short base_long
ext: ext_short ext_long
short: base_short ext_short
long: base_long ext_long

base_short:
	@for b in $(BASE_SHORT_BENCHES); do $(MAKE) $$b || exit 1; done

base_long:
	@for b in $(BASE_LONG_BENCHES); do $(MAKE) $$b || exit 1; done

ext_short:
	@for b in $(EXT_SHORT_BENCHES); do $(MAKE) $$b || exit 1; done

ext_long:
	@for b in $(EXT_LONG_BENCHES); do $(MAKE) $$b || exit 1; done

nsichneu: start.o embench_main.o embench_libc.o
	$(MAKE) -C bench/base/short/nsichneu
	mkdir -p $(OBJDIR)/nsichneu
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o embench_main.o embench_libc.o bench/base/short/nsichneu/nsichneu.a -lgcc -o $(OBJDIR)/nsichneu/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/nsichneu/main.elf > $(OBJDIR)/nsichneu/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/nsichneu/main.elf $(OBJDIR)/nsichneu/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/nsichneu/inst_data.bin $(OBJDIR)/nsichneu/

slre: start.o embench_main.o embench_libc.o
	$(MAKE) -C bench/base/short/slre
	mkdir -p $(OBJDIR)/slre
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o embench_main.o embench_libc.o bench/base/short/slre/slre.a -lgcc -o $(OBJDIR)/slre/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/slre/main.elf > $(OBJDIR)/slre/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/slre/main.elf $(OBJDIR)/slre/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/slre/inst_data.bin $(OBJDIR)/slre/

huffbench: start.o embench_main.o embench_libc.o
	$(MAKE) -C bench/base/short/huffbench
	mkdir -p $(OBJDIR)/huffbench
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o embench_main.o embench_libc.o bench/base/short/huffbench/huffbench.a -lgcc -o $(OBJDIR)/huffbench/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/huffbench/main.elf > $(OBJDIR)/huffbench/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/huffbench/main.elf $(OBJDIR)/huffbench/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/huffbench/inst_data.bin $(OBJDIR)/huffbench/

json_parser: start.o
	$(MAKE) -C bench/base/short/json_parser
	mkdir -p $(OBJDIR)/json_parser
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/base/short/json_parser/json_parser.a -lgcc -o $(OBJDIR)/json_parser/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/json_parser/main.elf > $(OBJDIR)/json_parser/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/json_parser/main.elf $(OBJDIR)/json_parser/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/json_parser/inst_data.bin $(OBJDIR)/json_parser/

coremark: start.o
	$(MAKE) -C bench/base/short/coremark
	mkdir -p $(OBJDIR)/coremark
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/base/short/coremark/coremark.a -lgcc -o $(OBJDIR)/coremark/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/coremark/main.elf > $(OBJDIR)/coremark/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/coremark/main.elf $(OBJDIR)/coremark/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/coremark/inst_data.bin $(OBJDIR)/coremark/

bigint: start.o
	$(MAKE) -C bench/base/short/bigint
	mkdir -p $(OBJDIR)/bigint
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/base/short/bigint/bigint.a -lgcc -o $(OBJDIR)/bigint/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/bigint/main.elf > $(OBJDIR)/bigint/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/bigint/main.elf $(OBJDIR)/bigint/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/bigint/inst_data.bin $(OBJDIR)/bigint/

chacha20: start.o
	$(MAKE) -C bench/base/short/chacha20
	mkdir -p $(OBJDIR)/chacha20
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/base/short/chacha20/chacha20.a -lgcc -o $(OBJDIR)/chacha20/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/chacha20/main.elf > $(OBJDIR)/chacha20/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/chacha20/main.elf $(OBJDIR)/chacha20/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/chacha20/inst_data.bin $(OBJDIR)/chacha20/

stream: start.o
	$(MAKE) -C bench/base/short/stream
	mkdir -p $(OBJDIR)/stream
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/base/short/stream/stream.a -lgcc -o $(OBJDIR)/stream/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/stream/main.elf > $(OBJDIR)/stream/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/stream/main.elf $(OBJDIR)/stream/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/stream/inst_data.bin $(OBJDIR)/stream/

rbtree: start.o
	$(MAKE) -C bench/base/short/rbtree
	mkdir -p $(OBJDIR)/rbtree
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/base/short/rbtree/rbtree.a -lgcc -o $(OBJDIR)/rbtree/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/rbtree/main.elf > $(OBJDIR)/rbtree/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/rbtree/main.elf $(OBJDIR)/rbtree/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/rbtree/inst_data.bin $(OBJDIR)/rbtree/

lz: start.o
	$(MAKE) -C bench/base/short/lz
	mkdir -p $(OBJDIR)/lz
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/base/short/lz/lz.a -lgcc -o $(OBJDIR)/lz/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/lz/main.elf > $(OBJDIR)/lz/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/lz/main.elf $(OBJDIR)/lz/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/lz/inst_data.bin $(OBJDIR)/lz/

gemm: start.o
	$(MAKE) -C bench/ext/short/gemm
	mkdir -p $(OBJDIR)/gemm
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/ext/short/gemm/gemm.a -lgcc -o $(OBJDIR)/gemm/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/gemm/main.elf > $(OBJDIR)/gemm/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/gemm/main.elf $(OBJDIR)/gemm/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/gemm/inst_data.bin $(OBJDIR)/gemm/

ntt: start.o
	$(MAKE) -C bench/ext/short/ntt
	mkdir -p $(OBJDIR)/ntt
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/ext/short/ntt/ntt.a -lgcc -o $(OBJDIR)/ntt/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/ntt/main.elf > $(OBJDIR)/ntt/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/ntt/main.elf $(OBJDIR)/ntt/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/ntt/inst_data.bin $(OBJDIR)/ntt/

stencil: start.o
	$(MAKE) -C bench/ext/short/stencil
	mkdir -p $(OBJDIR)/stencil
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/ext/short/stencil/stencil.a -lgcc -o $(OBJDIR)/stencil/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/stencil/main.elf > $(OBJDIR)/stencil/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/stencil/main.elf $(OBJDIR)/stencil/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/stencil/inst_data.bin $(OBJDIR)/stencil/

cholesky: start.o
	$(MAKE) -C bench/ext/short/cholesky
	mkdir -p $(OBJDIR)/cholesky
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_short.ld start.o  bench/ext/short/cholesky/cholesky.a -lgcc -o $(OBJDIR)/cholesky/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/cholesky/main.elf > $(OBJDIR)/cholesky/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/cholesky/main.elf $(OBJDIR)/cholesky/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/cholesky/inst_data.bin $(OBJDIR)/cholesky/

sqlite: start_long.o bare_libc.o
	$(MAKE) -C bench/base/long/sqlite
	mkdir -p $(OBJDIR)/sqlite
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_long.ld start_long.o bare_libc.o bench/base/long/sqlite/sqlite.a -lgcc -o $(OBJDIR)/sqlite/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/sqlite/main.elf > $(OBJDIR)/sqlite/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/sqlite/main.elf $(OBJDIR)/sqlite/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/sqlite/inst_data.bin $(OBJDIR)/sqlite/

tcc: start_long.o bare_libc.o
	$(MAKE) -C bench/base/long/tcc
	mkdir -p $(OBJDIR)/tcc
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_long.ld start_long.o bare_libc.o bench/base/long/tcc/tcc.a -lgcc -o $(OBJDIR)/tcc/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/tcc/main.elf > $(OBJDIR)/tcc/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/tcc/main.elf $(OBJDIR)/tcc/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/tcc/inst_data.bin $(OBJDIR)/tcc/

bzip2: start_long.o bare_libc.o
	$(MAKE) -C bench/base/long/bzip2
	mkdir -p $(OBJDIR)/bzip2
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_long.ld start_long.o bare_libc.o bench/base/long/bzip2/bzip2.a -lgcc -o $(OBJDIR)/bzip2/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/bzip2/main.elf > $(OBJDIR)/bzip2/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/bzip2/main.elf $(OBJDIR)/bzip2/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/bzip2/inst_data.bin $(OBJDIR)/bzip2/

picosat: start_long.o bare_libc.o
	$(MAKE) -C bench/base/long/picosat
	mkdir -p $(OBJDIR)/picosat
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_long.ld start_long.o bare_libc.o bench/base/long/picosat/picosat.a -lgcc -o $(OBJDIR)/picosat/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/picosat/main.elf > $(OBJDIR)/picosat/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/picosat/main.elf $(OBJDIR)/picosat/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/picosat/inst_data.bin $(OBJDIR)/picosat/

libtommath: start_long.o bare_libc.o
	$(MAKE) -C bench/ext/long/libtommath
	mkdir -p $(OBJDIR)/libtommath
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_long.ld start_long.o bare_libc.o bench/ext/long/libtommath/libtommath.a -lgcc -o $(OBJDIR)/libtommath/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/libtommath/main.elf > $(OBJDIR)/libtommath/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/libtommath/main.elf $(OBJDIR)/libtommath/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/libtommath/inst_data.bin $(OBJDIR)/libtommath/

kissfft: start_long.o bare_libc.o
	$(MAKE) -C bench/ext/long/kissfft
	mkdir -p $(OBJDIR)/kissfft
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T link_long.ld start_long.o bare_libc.o bench/ext/long/kissfft/kissfft.a -lgcc -o $(OBJDIR)/kissfft/main.elf
	$(CROSS_COMPILE)objdump --disassemble-all -S $(OBJDIR)/kissfft/main.elf > $(OBJDIR)/kissfft/test.s
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/kissfft/main.elf $(OBJDIR)/kissfft/inst_data.bin
	$(MAKE) convert && ./convert $(OBJDIR)/kissfft/inst_data.bin $(OBJDIR)/kissfft/

start.o: start.S
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) $(SHORT_INC) -c $< -o $@

embench_main.o: lib/embench_main.c
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) $(SHORT_INC) -c $< -o $@

embench_libc.o: lib/embench_libc.c
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) $(SHORT_INC) -c $< -o $@

start_long.o: start_long.S
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) $(LONG_INC) -c $< -o $@

bare_libc.o: lib/bare_libc.c
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) $(LONG_INC) -c $< -o $@

convert: convert.c
	gcc -O2 -o convert convert.c

allbench:
	@echo "Building allbench loader + 20 sub-payloads at 0x1C010000 ($(OBJDIR)/allbench/inst_data.bin)"
	mkdir -p $(OBJDIR)/allbench/sub
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) $(SHORT_INC) -c allbench/loader_start.S -o $(OBJDIR)/allbench/loader_start.o
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) $(SHORT_INC) -c allbench/loader_main.c -o $(OBJDIR)/allbench/loader_main.o
	$(CROSS_COMPILE)gcc $(COMMON_FLAGS) -T allbench/link_loader.ld $(OBJDIR)/allbench/loader_start.o $(OBJDIR)/allbench/loader_main.o -lgcc -o $(OBJDIR)/allbench/loader.elf
	$(CROSS_COMPILE)objcopy -O binary $(OBJDIR)/allbench/loader.elf $(OBJDIR)/allbench/loader.bin
	python3 scripts/pack_allbench.py --loader $(OBJDIR)/allbench/loader.bin --bins-dir $(OBJDIR)/allbench/sub --out $(OBJDIR)/allbench/inst_data.bin

clean:
	rm -f *.o convert
	rm -rf $(OBJDIR)/*
	$(MAKE) -C bench clean

reset: clean

help:
	@echo "Usage: make [all | base | ext | short | long | base_short | base_long | ext_short | ext_long | <bench_name> | clean]"
	@echo "Options: MODE=fpga|simu  SCALE=FULL|SMOKE"
