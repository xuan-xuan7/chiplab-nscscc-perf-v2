#include "bench_common.h"

#define SHORT_BYTES (512u * 1024u)
#define FULL_BYTES  (512u * 1024u)

static char json_buf[FULL_BYTES + 128u];

static uint32_t build_json_stream(uint32_t target_bytes, uint32_t *out_expected_recs)
{
    static const char tmpl[] = "{\"id\":1042,\"temp\":265,\"volt\":3312,\"status\":\"ok\",\"crc\":91827},";
    uint32_t pos = 0;
    json_buf[pos++] = '[';
    uint32_t rec_id = 0;
    while (pos + 80u < target_bytes) {
        for (uint32_t k = 0; tmpl[k] != '\0'; ++k) {
            char c = tmpl[k];
            if (k == 6) c = (char)('1' + (rec_id % 9u));
            else if (k == 18) c = (char)('0' + ((rec_id >> 2) % 10u));
            else if (k == 30) c = (char)('0' + ((rec_id >> 4) % 10u));
            json_buf[pos++] = c;
        }
        ++rec_id;
    }
    if (pos > 1u && json_buf[pos - 1u] == ',') --pos;
    json_buf[pos++] = ']';
    json_buf[pos] = '\0';
    *out_expected_recs = rec_id;
    return pos;
}

typedef enum {
    ST_SEEK_OBJ = 0,
    ST_IN_KEY,
    ST_AFTER_KEY,
    ST_SEEK_VAL,
    ST_IN_NUM,
    ST_IN_STR
} parse_state_t;

static uint32_t parse_json_telemetry(const char *buf, uint32_t len, uint32_t *out_records, uint64_t *out_sum)
{
    parse_state_t st = ST_SEEK_OBJ;
    uint32_t records = 0;
    uint32_t key_hash = 2166136261u;
    uint32_t cur_num = 0;
    uint64_t sum = 0;
    uint32_t str_hash = 0;

    for (uint32_t i = 0; i < len; ++i) {
        char ch = buf[i];
        switch (st) {
        case ST_SEEK_OBJ:
            if (ch == '{') {
                ++records;
            } else if (ch == '"') {
                st = ST_IN_KEY;
                key_hash = 2166136261u;
            }
            break;
        case ST_IN_KEY:
            if (ch == '"') {
                st = ST_AFTER_KEY;
            } else {
                key_hash = (key_hash ^ (uint8_t)ch) * 16777619u;
            }
            break;
        case ST_AFTER_KEY:
            if (ch == ':') {
                st = ST_SEEK_VAL;
            }
            break;
        case ST_SEEK_VAL:
            if (ch >= '0' && ch <= '9') {
                cur_num = (uint32_t)(ch - '0');
                st = ST_IN_NUM;
            } else if (ch == '"') {
                str_hash = 5381u;
                st = ST_IN_STR;
            }
            break;
        case ST_IN_NUM:
            if (ch >= '0' && ch <= '9') {
                cur_num = cur_num * 10u + (uint32_t)(ch - '0');
            } else {
                sum += (uint64_t)(cur_num ^ (key_hash & 0xFFu));
                st = (ch == '}') ? ST_SEEK_OBJ : ST_SEEK_OBJ;
            }
            break;
        case ST_IN_STR:
            if (ch == '"') {
                sum += (uint64_t)(str_hash & 0xFFFFu);
                st = ST_SEEK_OBJ;
            } else {
                str_hash = ((str_hash << 5) + str_hash) ^ (uint8_t)ch;
            }
            break;
        }
    }
    *out_records = records;
    *out_sum = sum;
    return (uint32_t)(sum ^ (sum >> 32) ^ records);
}

#ifndef FULL_ROUNDS
#ifdef CALIB_MODE
#define FULL_ROUNDS 10u
#else
#define FULL_ROUNDS 8u
#endif
#endif

int main(void)
{
    uint32_t simu = SIMU_FLAG_REG;
    uint32_t target = simu ? SHORT_BYTES : FULL_BYTES;
    uint32_t rounds = simu ? 1u : FULL_ROUNDS;
    uint32_t expected_recs = 0;
    uint32_t len = build_json_stream(target, &expected_recs);

    SOC_TIMER_LO = 0;
    uint64_t t_soc0 = read_soc_timer();
    uint64_t t_cpu0 = read_cpu_cycle();

    uint32_t recs = 0, digest = 0;
    uint64_t sum = 0;
    for (uint32_t r = 0; r < rounds; ++r) {
        digest ^= parse_json_telemetry(json_buf, len, &recs, &sum);
    }

    uint64_t t_cpu1 = read_cpu_cycle();
    uint64_t t_soc1 = read_soc_timer();

    /* Verify record count matches exact structure outside timing */
    int ok = (recs == expected_recs) && (recs > 100u) && (sum > 0u);
    if (rounds == 1u && digest == 0u) ok = 0;

    bench_finish(ok, t_cpu1 - t_cpu0, t_soc1 - t_soc0);
    return 0;
}
