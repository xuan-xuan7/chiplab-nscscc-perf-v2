本目录是参照原 nscscc_perf 目录结构与编译方式整理的升级版性能测试目录（10+4+4+2 方案，全套 20 项 100% 无浮点纯整数/定点），所有负载均采用规范的原始命名（不含 short/long/l1/l2 等后缀及微架构提示词）。

1. 目录结构如下：

    +--./                       : 性能测试目录 (nscscc_perf_v2)
    |
    |--bench/                   : 20 项测试源码目录（每个子目录含独立 Makefile -> <name>.a）
    |   |--base/
    |   |   |--short/           : nsichneu, slre, huffbench, json_parser, coremark,
    |   |   |                     bigint, chacha20, stream, rbtree, lz
    |   |   |--long/            : sqlite, tcc, bzip2, picosat
    |   |--ext/
    |   |   |--short/           : gemm, ntt, stencil, cholesky
    |   |   |--long/            : libtommath, kissfft
    |
    |--include/                 : 编译所需的头文件目录
    |--lib/                     : 裸机运行时库源码（bare_libc.c、embench_main.c、embench_libc.c）
    |--obj/                     : 编译输出目录（obj/<程序名>/ 下生成 main.elf、inst_data.bin、test.s、axi_ram.coe、axi_ram.mif）
    |--start.S / link_short.ld  : 短负载（2 MiB）启动代码与链接脚本
    |--start_long.S / link_long.ld : 长应用（58 MiB）启动代码与链接脚本
    |--convert.c                : RAM 初始化文件（axi_ram.coe / axi_ram.mif）转换代码
    |--Makefile                 : 顶层编译脚本
    |--README.txt               : 本文件

2. 编译方法：

    make                   : 编译全部 20 项（默认 MODE=fpga, SCALE=FULL），产物输出至 obj/<程序名>/
    make base / make ext   : 分别编译基础通用部分（10+4）或计算密集扩展部分（4+2）
    make short / make long : 分别编译全部 14 项短负载（支持 MODE=simu）或 6 项长应用（支持 SCALE=SMOKE）
    make base_short / base_long / ext_short / ext_long : 按 4 个子分组单独批量编译
    make <程序名>          : 单独编译某一项，例如：make lz 或 make libtommath
    make clean             : 清除全部 .o / .a / obj/ 下生成文件
