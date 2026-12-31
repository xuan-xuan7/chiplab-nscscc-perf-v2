#include "bare_libc.h"
#include "sqlite3.h"

#if defined(SCALE_SMOKE)
#define N_ITEMS      2000
#define N_LOGS       4000
#define N_RANGE_Q    200
#define POOL_BYTES   (4u * 1024u * 1024u)
#elif defined(SCALE_MED)
#define N_ITEMS      8000
#define N_LOGS       16000
#define N_RANGE_Q    600
#define POOL_BYTES   (8u * 1024u * 1024u)
#else
#define N_ITEMS      25000
#define N_LOGS       50000
#define N_RANGE_Q    18000
#define POOL_BYTES   (32u * 1024u * 1024u)
#endif

static int dummy_xOpen(sqlite3_vfs *vfs, const char *zName, sqlite3_file *pFile, int flags, int *pOutFlags)
{
    (void)vfs; (void)zName; (void)pFile; (void)flags; (void)pOutFlags;
    return SQLITE_CANTOPEN;
}
static int dummy_xDelete(sqlite3_vfs *vfs, const char *zName, int syncDir)
{
    (void)vfs; (void)zName; (void)syncDir;
    return SQLITE_OK;
}
static int dummy_xAccess(sqlite3_vfs *vfs, const char *zName, int flags, int *pResOut)
{
    (void)vfs; (void)zName; (void)flags;
    *pResOut = 0;
    return SQLITE_OK;
}
static int dummy_xFullPathname(sqlite3_vfs *vfs, const char *zName, int nOut, char *zOut)
{
    (void)vfs;
    strncpy(zOut, zName, (size_t)nOut - 1u);
    zOut[nOut - 1] = '\0';
    return SQLITE_OK;
}
static int dummy_xRandomness(sqlite3_vfs *vfs, int nByte, char *zOut)
{
    (void)vfs;
    uint32_t s = 0x13579BDFu;
    for (int i = 0; i < nByte; ++i) {
        s = s * 1664525u + 1013904223u;
        zOut[i] = (char)(s >> 24);
    }
    return nByte;
}
static int dummy_xSleep(sqlite3_vfs *vfs, int microseconds)
{
    (void)vfs; (void)microseconds;
    return 0;
}
static int dummy_xCurrentTimeInt64(sqlite3_vfs *vfs, sqlite3_int64 *piNow)
{
    (void)vfs;
    *piNow = 2460000LL * 86400000LL;
    return SQLITE_OK;
}

static sqlite3_vfs bare_vfs = {
    2,                  /* iVersion */
    0,                  /* szOsFile */
    256,                /* mxPathname */
    0,                  /* pNext */
    "bare_mem",         /* zName */
    0,                  /* pAppData */
    dummy_xOpen,
    dummy_xDelete,
    dummy_xAccess,
    dummy_xFullPathname,
    0, 0, 0, 0,
    dummy_xRandomness,
    dummy_xSleep,
    0,
    0,
    dummy_xCurrentTimeInt64,
    0, 0, 0
};

int sqlite3_os_init(void)
{
    return sqlite3_vfs_register(&bare_vfs, 1);
}

int sqlite3_os_end(void)
{
    return SQLITE_OK;
}

int main(void)
{
    void *pool = malloc(POOL_BYTES);
    if (!pool) {
        bench_finish(0, 0, 0);
        return 1;
    }
    if (sqlite3_config(SQLITE_CONFIG_HEAP, pool, (int)POOL_BYTES, 64) != SQLITE_OK) {
        bench_finish(0, 0, 0);
        return 1;
    }
    if (sqlite3_initialize() != SQLITE_OK) {
        bench_finish(0, 0, 0);
        return 1;
    }

    int ok = 1;
    sqlite3 *db = NULL;
    sqlite3_int64 final_cnt = 0;
    sqlite3_int64 final_sum = 0;
    sqlite3_int64 join_acc = 0;

    SOC_TIMER_LO = 0;
    uint64_t t0 = read_soc_timer();
    uint64_t c0 = read_cpu_cycle();

    if (sqlite3_open(":memory:", &db) != SQLITE_OK) ok = 0;

    if (ok && sqlite3_exec(db,
        "PRAGMA journal_mode=OFF; PRAGMA synchronous=OFF;"
        "CREATE TABLE items(id INTEGER PRIMARY KEY, cat INTEGER, val INTEGER, tag TEXT);"
        "CREATE TABLE logs(lid INTEGER PRIMARY KEY, item_id INTEGER, delta INTEGER, flag INTEGER);",
        NULL, NULL, NULL) != SQLITE_OK) ok = 0;

    if (ok) {
        sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL);
        sqlite3_stmt *ins_i = NULL;
        if (sqlite3_prepare_v2(db, "INSERT INTO items(id,cat,val,tag) VALUES(?1,?2,?3,?4);", -1, &ins_i, NULL) != SQLITE_OK) {
            ok = 0;
        } else {
            uint32_t rng = 0xCAFEBABEu;
            char tagbuf[24];
            for (int i = 1; i <= N_ITEMS && ok; ++i) {
                rng = rng * 1664525u + 1013904223u;
                int cat = (int)(rng % 32u);
                int val = (int)((rng >> 8) % 10000u);
                snprintf(tagbuf, sizeof(tagbuf), "k%02d_%04x", cat, (unsigned)(rng >> 16));
                sqlite3_bind_int(ins_i, 1, i);
                sqlite3_bind_int(ins_i, 2, cat);
                sqlite3_bind_int(ins_i, 3, val);
                sqlite3_bind_text(ins_i, 4, tagbuf, -1, SQLITE_STATIC);
                if (sqlite3_step(ins_i) != SQLITE_DONE) ok = 0;
                sqlite3_reset(ins_i);
            }
            sqlite3_finalize(ins_i);
        }

        sqlite3_stmt *ins_l = NULL;
        if (ok && sqlite3_prepare_v2(db, "INSERT INTO logs(lid,item_id,delta,flag) VALUES(?1,?2,?3,?4);", -1, &ins_l, NULL) != SQLITE_OK) {
            ok = 0;
        } else if (ok) {
            uint32_t rng = 0xDEADBEEFu;
            for (int l = 1; l <= N_LOGS && ok; ++l) {
                rng = rng * 1664525u + 1013904223u;
                int iid = 1 + (int)(rng % (uint32_t)N_ITEMS);
                int delta = (int)((rng >> 12) % 200u) - 100;
                int flag = (int)((rng >> 20) & 3u);
                sqlite3_bind_int(ins_l, 1, l);
                sqlite3_bind_int(ins_l, 2, iid);
                sqlite3_bind_int(ins_l, 3, delta);
                sqlite3_bind_int(ins_l, 4, flag);
                if (sqlite3_step(ins_l) != SQLITE_DONE) ok = 0;
                sqlite3_reset(ins_l);
            }
            sqlite3_finalize(ins_l);
        }
        sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
    }

    if (ok && sqlite3_exec(db,
        "CREATE INDEX idx_items_cat ON items(cat, val);"
        "CREATE INDEX idx_logs_item ON logs(item_id);",
        NULL, NULL, NULL) != SQLITE_OK) ok = 0;

    if (ok) {
        sqlite3_stmt *rq = NULL;
        if (sqlite3_prepare_v2(db, "SELECT COALESCE(SUM(val),0) FROM items WHERE cat=?1 AND val BETWEEN ?2 AND ?3;", -1, &rq, NULL) == SQLITE_OK) {
            for (int q = 0; q < N_RANGE_Q && ok; ++q) {
                int cat = q & 31;
                int lo = (q * 73) % 5000;
                sqlite3_bind_int(rq, 1, cat);
                sqlite3_bind_int(rq, 2, lo);
                sqlite3_bind_int(rq, 3, lo + 2500);
                if (sqlite3_step(rq) == SQLITE_ROW) {
                    join_acc ^= sqlite3_column_int64(rq, 0);
                } else {
                    ok = 0;
                }
                sqlite3_reset(rq);
            }
            sqlite3_finalize(rq);
        } else ok = 0;
    }

    if (ok) {
        sqlite3_stmt *jq = NULL;
        const char *join_sql =
            "SELECT i.cat, COUNT(*), SUM(i.val + l.delta) FROM items i JOIN logs l ON i.id = l.item_id "
            "WHERE l.flag = 1 GROUP BY i.cat ORDER BY i.cat;";
        if (sqlite3_prepare_v2(db, join_sql, -1, &jq, NULL) == SQLITE_OK) {
            while (sqlite3_step(jq) == SQLITE_ROW) {
                join_acc += sqlite3_column_int64(jq, 1) * 131LL + sqlite3_column_int64(jq, 2);
            }
            sqlite3_finalize(jq);
        } else ok = 0;
    }

    if (ok && sqlite3_exec(db,
        "UPDATE items SET val = val + 7 WHERE (id % 4) = 0;"
        "DELETE FROM logs WHERE (lid % 8) = 0;",
        NULL, NULL, NULL) != SQLITE_OK) ok = 0;

    if (ok) {
        sqlite3_stmt *fq = NULL;
        if (sqlite3_prepare_v2(db, "SELECT COUNT(*), SUM(val) FROM items;", -1, &fq, NULL) == SQLITE_OK) {
            if (sqlite3_step(fq) == SQLITE_ROW) {
                final_cnt = sqlite3_column_int64(fq, 0);
                final_sum = sqlite3_column_int64(fq, 1);
            } else ok = 0;
            sqlite3_finalize(fq);
        } else ok = 0;
    }

    uint64_t c1 = read_cpu_cycle();
    uint64_t t1 = read_soc_timer();

    if (ok) {
        sqlite3_stmt *ic = NULL;
        if (sqlite3_prepare_v2(db, "PRAGMA integrity_check;", -1, &ic, NULL) == SQLITE_OK) {
            if (sqlite3_step(ic) == SQLITE_ROW) {
                const unsigned char *txt = sqlite3_column_text(ic, 0);
                if (!txt || strcmp((const char *)txt, "ok") != 0) ok = 0;
            } else ok = 0;
            sqlite3_finalize(ic);
        } else ok = 0;
    }

    if (final_cnt != (sqlite3_int64)N_ITEMS || final_sum <= 0 || join_acc == 0) ok = 0;

    if (db) sqlite3_close(db);
    sqlite3_shutdown();
    free(pool);

    bench_finish(ok, c1 - c0, t1 - t0);
    return ok ? 0 : 1;
}
