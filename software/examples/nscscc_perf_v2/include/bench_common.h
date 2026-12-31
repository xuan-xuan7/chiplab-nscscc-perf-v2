#ifndef BENCH_COMMON_H
#define BENCH_COMMON_H

#include <stdint.h>

#define CONFREG_CR0      (*(volatile uint32_t *)0xbfaf8000)
#define CONFREG_CR1      (*(volatile uint32_t *)0xbfaf8004)
#define CONFREG_CR2      (*(volatile uint32_t *)0xbfaf8008)
#define CONFREG_CR3      (*(volatile uint32_t *)0xbfaf800c)
#define CONFREG_CR4      (*(volatile uint32_t *)0xbfaf8010)
#define SOC_TIMER_LO     (*(volatile uint32_t *)0xbfafe000)
#define SOC_TIMER_HI     (*(volatile uint32_t *)0xbfafe004)
#define LED_ADDR         (*(volatile uint32_t *)0xbfaff020)
#define LED_RG0          (*(volatile uint32_t *)0xbfaff030)
#define LED_RG1          (*(volatile uint32_t *)0xbfaff040)
#define NUM_ADDR         (*(volatile uint32_t *)0xbfaff050)
#define SWITCH_ADDR      (*(volatile uint32_t *)0xbfaff060)
#define FLAG_ADDR        (*(volatile uint32_t *)0xbfaff030)
#define VIRTUAL_UART_REG (*(volatile uint32_t *)0xbfafff10)
#define SIMU_FLAG_REG    (*(volatile uint32_t *)0xbfafff20)
#define UART16550_THR    (*(volatile uint8_t *)0xbfe001e0)
#define UART16550_LSR    (*(volatile uint8_t *)0xbfe001e5)

static inline uint64_t read_cpu_cycle(void)
{
    uint32_t lo, hi, hi2;
    do {
        __asm__ volatile("rdcntvh.w %0" : "=r"(hi));
        __asm__ volatile("rdcntvl.w %0" : "=r"(lo));
        __asm__ volatile("rdcntvh.w %0" : "=r"(hi2));
    } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}

static inline uint64_t read_soc_timer(void)
{
    uint32_t lo = SOC_TIMER_LO;
    uint32_t hi = SOC_TIMER_HI;
    return ((uint64_t)hi << 32) | lo;
}

static inline uint32_t crc32_bitwise(const uint8_t *buf, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < len; ++i) {
        crc ^= buf[i];
        for (int b = 0; b < 8; ++b) {
            uint32_t mask = -(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

static inline void bench_uart_putc(char c)
{
    if (SIMU_FLAG_REG != 0u) {
        VIRTUAL_UART_REG = (uint32_t)(uint8_t)c;
        return;
    }
    for (uint32_t tries = 0u; tries < 200000u; ++tries) {
        if ((UART16550_LSR & 0x20u) != 0u) {
            UART16550_THR = (uint8_t)c;
            return;
        }
    }
}

static inline void bench_uart_puts(const char *s)
{
    while (*s != '\0') {
        bench_uart_putc(*s++);
    }
}

static inline void bench_uart_puthex32(uint32_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    for (int i = 28; i >= 0; i -= 4) {
        bench_uart_putc(hex[(v >> i) & 0xFu]);
    }
}

static inline void bench_uart_puthex64(uint64_t v)
{
    bench_uart_puts("0x");
    bench_uart_puthex32((uint32_t)(v >> 32));
    bench_uart_putc('_');
    bench_uart_puthex32((uint32_t)(v & 0xFFFFFFFFu));
}

#define ALLBENCH_MAILBOX_ADDR 0xBC00F000u
#define ALLBENCH_MAGIC        0x414C4232u

typedef struct {
    volatile uint32_t magic;
    volatile uint32_t pass;
    volatile uint64_t cpu_elapsed;
    volatile uint64_t soc_elapsed;
    volatile uint32_t loader_ra;
    volatile uint32_t loader_sp;
} allbench_mailbox_t;

static inline void bench_finish(int pass, uint64_t cpu_elapsed, uint64_t soc_elapsed)
{
    allbench_mailbox_t *mb = (allbench_mailbox_t *)ALLBENCH_MAILBOX_ADDR;
    if (mb->magic == ALLBENCH_MAGIC) {
        mb->pass = pass ? 1u : 0u;
        mb->cpu_elapsed = cpu_elapsed;
        mb->soc_elapsed = soc_elapsed;
        uint32_t ret_ra = mb->loader_ra;
        uint32_t ret_sp = mb->loader_sp;
        __asm__ volatile(
            "move $sp, %0\n\t"
            "move $ra, %1\n\t"
            "jr   $ra\n\t"
            :
            : "r"(ret_sp), "r"(ret_ra)
            : "memory"
        );
    }

    CONFREG_CR0 = (uint32_t)(cpu_elapsed & 0xFFFFFFFFu);
    CONFREG_CR1 = (uint32_t)(cpu_elapsed >> 32);
    CONFREG_CR2 = (uint32_t)(soc_elapsed & 0xFFFFFFFFu);
    CONFREG_CR3 = (uint32_t)(soc_elapsed >> 32);
    uint32_t num_default = (uint32_t)(soc_elapsed & 0xFFFFFFFFu);
    if (num_default == 0u) {
        num_default = (uint32_t)(cpu_elapsed & 0xFFFFFFFFu) | 1u;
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
    CONFREG_CR4 = (uint32_t)(soc_elapsed & 0xFFFFFFFFu);

    /* Post-ROI output: zero impact on measured counters or CI JTAG AXI polling */
    bench_uart_puts(pass ? "[nscscc_perf_v2] PASS!\r\n" : "[nscscc_perf_v2] FAIL!\r\n");
    bench_uart_puts("soc_count_64 = ");
    bench_uart_puthex64(soc_elapsed);
    bench_uart_puts("\r\ncpu_count_64 = ");
    bench_uart_puthex64(cpu_elapsed);
    bench_uart_puts("\r\n");

    /* On real FPGA (SIMU_FLAG == 0), switch[7:6] selects counter & half-word on 7-seg */
    if (SIMU_FLAG_REG == 0u) {
        for (;;) {
            uint32_t sel = (SWITCH_ADDR >> 6) & 0x3u;
            switch (sel) {
                case 0u: NUM_ADDR = (uint32_t)(soc_elapsed & 0xFFFFFFFFu); break;
                case 1u: NUM_ADDR = (uint32_t)(soc_elapsed >> 32);         break;
                case 2u: NUM_ADDR = (uint32_t)(cpu_elapsed & 0xFFFFFFFFu); break;
                default: NUM_ADDR = (uint32_t)(cpu_elapsed >> 32);         break;
            }
        }
    }
}

#endif
