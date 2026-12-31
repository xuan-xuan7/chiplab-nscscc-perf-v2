# `nscscc_perf_v2` 竞赛性能评测套件（10+4+4+2）

本目录遵循 `chiplab/software/examples/nscscc_perf` 组织方式，包含升级后的 **20 项无浮点纯整数/定点负载**（10 基础短 + 4 基础长 + 4 扩展短 + 2 扩展长），采用 **40:60（14 短负载占 40% : 6 长应用占 60%）加权几何平均** 计分流程。

## 1. 编译构建

```bash
# 编译全部 20 项：输出至 obj/<name>/inst_data.bin
make all MODE=fpga SCALE=FULL

# 可按分组单独编译：base / ext / short / long / base_short / base_long / ext_short / ext_long
make base
make long
```

## 2. 竞赛标准上板评测流程

```bash
# 一键执行：20 项上板评测 → 自动按 40:60 加权计算综合加速比与榜单
python3 scripts/run_competition_eval.py \
  --team MyTeam \
  --bit /path/to/board.bit \
  --ltx /path/to/board.ltx \
  --cpu-mhz 85.0 \
  --base /path/to/openla500_public.csv
```

也可直接调用 `fpga/nscscc-team/run_vivado/run_bench_v2.tcl` 执行 `manifests/public_inputA.tsv`。

## 3. 官方计分公式

- **功能准入**：全部 **20 项** 均须通过自检（**`20/20 flag=1`**）。
- **总分公式**：基于相对参考基线核（默认 `OpenLA500`）的 `soc_count` 总耗时加速比，采用短/长分组加权几何平均：
  `S = GM(Short14)^0.40 × GM(Long6)^0.60`
  （14 项短负载合占 40%，单项 `2.86%`；6 项长应用合占 60%，单项 `10.00%`；长/短单项权重比 `3.50×`）。

## 4. 线下串口、仿真终端与板载 64 位数码管读数

所有读数输出均位于 ROI 计时结束并写入 `CONFREG_CR0–CR3` 之后，对计时成绩与 CI JTAG AXI 自动化读取零干扰：

- **线下 UART 串口（`SIMU_FLAG == 0`，115200 bps, 8N1）与仿真虚拟串口（`SIMU_FLAG != 0`，写 `0xbfafff10`）**：每项结束自动输出 3 行明文：
  ```text
  [nscscc_perf_v2] PASS!
  soc_count_64 = 0xHHHHHHHH_LLLLLLLL
  cpu_count_64 = 0xHHHHHHHH_LLLLLLLL
  ```
- **开发板 LED 与 8 位数码管（`switch[7:6]` 四档切换）**：绿灯 `LED_RG0=1` + 16 颗 LED 全亮为 `PASS`；红灯 `LED_RG0=2` 为 `FAIL`。拨码开关 `switch[7:6]`：`00` 显示 `soc_count_64[31:0]`，`01` 显示 `soc_count_64[63:32]`，`10` 显示 `cpu_count_64[31:0]`，`11` 显示 `cpu_count_64[63:32]`。

## 5. 统一单镜像 `allbench`（拨码选 1–20 单跑 / 选 0 一键全跑 20 项）

与原版 `nscscc_perf/obj/allbench/inst_data.bin` 对齐并增强：通过 `allbench_loader`（`0x1C00_0000`）+ 20 项子载荷打包（`ALBD` 格式，链接地址 `0x1C01_0000`，仅 `~1.37 MiB`），支持单次下载后按拨码开关 **`switch[4:0]`**（沿用原版 `xori 0x1f`，向上=1、向下=0）切换运行模式：

- **`switch[4:0] = 1..20`**：运行对应第 `1–20` 项（`1=nsichneu .. 10=lz, 11=gemm .. 14=cholesky, 15=sqlite .. 20=kissfft`），显示该项 64 位读数；
- **`switch[4:0] = 0`（低 5 位全向下）**：自动依次运行全部 20 项，串口实时打印 `[i/20] <name> PASS/FAIL soc=... cpu=...`，并在结束时将累计总 `total_soc_64`、`total_cpu_64` 与总通过标志写入 `CONFREG_CR0–CR3` / LED / `switch[7:6]` 四档数码管。

```bash
# 构建统一单镜像（需先准备 20 项 0x1C01_0000 子载荷至 obj/allbench/sub/）
make allbench
# run_bench_v2.tcl 使用 allbench64 模式（case_id=0 为全跑，1..20 为单跑）
```
