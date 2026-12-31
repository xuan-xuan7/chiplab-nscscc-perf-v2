#include <stdint.h>
#include "bench_common.h"

#define BUNDLE_STAGE_ADDR  0x1C004000u
#define BUNDLE_SAFE_ADDR   0x1F700000u
#define BUNDLE_MAGIC       0x414C4244u /* "ALBD" */
#define PAYLOAD_RUN_ADDR   0x1C010000u
#define MAILBOX_UNCACHED   0xBC00F000u /* Uncached DMW1 alias of 0x1C00F000 */
#define RESULTS_UNCACHED   0xBC00F100u /* Uncached DMW1 alias of 0x1C00F100 */
#define NUM_WORKLOADS      20u

typedef struct {
    volatile uint32_t id;
    volatile uint32_t pass;
    volatile uint64_t cpu_elapsed;
    volatile uint64_t soc_elapsed;
} allbench_item_res_t;

typedef struct {
    uint32_t id;
    uint32_t offset;
    uint32_t size;
    uint32_t flags;
    char     name[16];
} allbench_entry_t;

typedef struct {
    uint32_t magic;
    uint32_t count;
    uint32_t total_size;
    uint32_t reserved;
    allbench_entry_t entries[NUM_WORKLOADS];
} allbench_bundle_t;

extern void loader_flush_caches(void);
extern void loader_invoke_payload(uint32_t entry, uint32_t mailbox_addr);

static void copy_words(uint32_t *dst, const uint32_t *src, uint32_t nbytes)
{
    uint32_t nwords = (nbytes + 3u) >> 2;
    for (uint32_t i = 0; i < nwords; ++i) {
        dst[i] = src[i];
    }
}

static void uart_putdec(uint32_t v)
{
    char buf[12];
    int i = 0;
    if (v == 0u) {
        bench_uart_putc('0');
        return;
    }
    while (v > 0u) {
        buf[i++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    while (i > 0) {
        bench_uart_putc(buf[--i]);
    }
}

static const allbench_bundle_t *ensure_bundle(void)
{
    allbench_bundle_t *stage = (allbench_bundle_t *)BUNDLE_STAGE_ADDR;
    const allbench_bundle_t *safe = (const allbench_bundle_t *)BUNDLE_SAFE_ADDR;
    /* Always prefer freshly downloaded bundle at 0x1C004000, then clear its magic */
    if (stage->magic == BUNDLE_MAGIC && stage->count == NUM_WORKLOADS && stage->total_size <= 0x300000u) {
        copy_words((uint32_t *)BUNDLE_SAFE_ADDR, (const uint32_t *)BUNDLE_STAGE_ADDR, stage->total_size);
        stage->magic = 0u;
        loader_flush_caches();
        return safe;
    }
    if (safe->magic == BUNDLE_MAGIC && safe->count == NUM_WORKLOADS) {
        return safe;
    }
    return 0;
}

static void publish_and_show(int pass, uint64_t cpu_total, uint64_t soc_total, const char *label)
{
    CONFREG_CR0 = (uint32_t)(cpu_total & 0xFFFFFFFFu);
    CONFREG_CR1 = (uint32_t)(cpu_total >> 32);
    CONFREG_CR2 = (uint32_t)(soc_total & 0xFFFFFFFFu);
    CONFREG_CR3 = (uint32_t)(soc_total >> 32);

    uint32_t num_default = (uint32_t)(soc_total & 0xFFFFFFFFu);
    if (num_default == 0u) {
        num_default = (uint32_t)(cpu_total & 0xFFFFFFFFu) | 1u;
    }
    NUM_ADDR = num_default;

    if (pass) {
        LED_RG1 = 1u;
        LED_RG0 = 1u;
        LED_ADDR = 0xFFFFu;
    } else {
        LED_RG1 = 1u;
        LED_RG0 = 2u;
        LED_ADDR = 0u;
    }
    CONFREG_CR4 = (uint32_t)(soc_total & 0xFFFFFFFFu);

    bench_uart_puts("[allbench_v2] ");
    bench_uart_puts(label);
    bench_uart_puts(pass ? " PASS!\r\n" : " FAIL!\r\n");
    bench_uart_puts("soc_count_64 = ");
    bench_uart_puthex64(soc_total);
    bench_uart_puts("\r\ncpu_count_64 = ");
    bench_uart_puthex64(cpu_total);
    bench_uart_puts("\r\n");

    if (SIMU_FLAG_REG == 0u) {
        for (;;) {
            uint32_t sel = (SWITCH_ADDR >> 6) & 0x3u;
            switch (sel) {
                case 0u: NUM_ADDR = (uint32_t)(soc_total & 0xFFFFFFFFu); break;
                case 1u: NUM_ADDR = (uint32_t)(soc_total >> 32);         break;
                case 2u: NUM_ADDR = (uint32_t)(cpu_total & 0xFFFFFFFFu); break;
                default: NUM_ADDR = (uint32_t)(cpu_total >> 32);         break;
            }
        }
    }
}

static int run_one(const allbench_bundle_t *bundle, uint32_t idx, uint64_t *out_cpu, uint64_t *out_soc)
{
    const allbench_entry_t *e = &bundle->entries[idx];
    const uint8_t *src = ((const uint8_t *)bundle) + e->offset;

    copy_words((uint32_t *)PAYLOAD_RUN_ADDR, (const uint32_t *)src, e->size);
    loader_flush_caches();

    allbench_mailbox_t *mb = (allbench_mailbox_t *)MAILBOX_UNCACHED;
    mb->magic = ALLBENCH_MAGIC;
    mb->pass = 0u;
    mb->cpu_elapsed = 0ull;
    mb->soc_elapsed = 0ull;

    loader_invoke_payload(PAYLOAD_RUN_ADDR, MAILBOX_UNCACHED);
    loader_flush_caches();

    mb->magic = 0u;
    *out_cpu = mb->cpu_elapsed;
    *out_soc = mb->soc_elapsed;
    return mb->pass ? 1 : 0;
}

void loader_main(void)
{
    const allbench_bundle_t *bundle = ensure_bundle();
    if (bundle == 0) {
        publish_and_show(0, 0ull, 0ull, "NO_BUNDLE");
        return;
    }

    /* Match legacy nscscc_perf switch[4:0] encoding: up=1, down=0 after xor 0x1f */
    uint32_t sel = (SWITCH_ADDR & 0x1Fu) ^ 0x1Fu;

    if (sel == 0u) {
        uint64_t total_cpu = 0ull;
        uint64_t total_soc = 0ull;
        int all_pass = 1;
        allbench_item_res_t *res = (allbench_item_res_t *)RESULTS_UNCACHED;

        for (uint32_t i = 0; i < NUM_WORKLOADS; ++i) {
            res[i].id = 0u;
            res[i].pass = 0u;
            res[i].cpu_elapsed = 0ull;
            res[i].soc_elapsed = 0ull;
        }

        bench_uart_puts("[allbench_v2] RUN ALL 20 WORKLOADS\r\n");
        for (uint32_t i = 0; i < NUM_WORKLOADS; ++i) {
            uint64_t c = 0ull, s = 0ull;
            int ok = run_one(bundle, i, &c, &s);
            if (!ok) all_pass = 0;
            total_cpu += c;
            total_soc += s;

            res[i].id = i + 1u;
            res[i].pass = ok ? 1u : 0u;
            res[i].cpu_elapsed = c;
            res[i].soc_elapsed = s;

            bench_uart_puts("[");
            uart_putdec(i + 1u);
            bench_uart_puts("/20] ");
            bench_uart_puts(bundle->entries[i].name);
            bench_uart_puts(ok ? " PASS soc=" : " FAIL soc=");
            bench_uart_puthex64(s);
            bench_uart_puts(" cpu=");
            bench_uart_puthex64(c);
            bench_uart_puts("\r\n");
        }
        publish_and_show(all_pass, total_cpu, total_soc, "ALL_20");
    } else if (sel >= 1u && sel <= NUM_WORKLOADS) {
        uint32_t idx = sel - 1u;
        uint64_t c = 0ull, s = 0ull;
        int ok = run_one(bundle, idx, &c, &s);
        publish_and_show(ok, c, s, bundle->entries[idx].name);
    } else {
        publish_and_show(0, 0ull, 0ull, "INVALID_SEL");
    }
}
