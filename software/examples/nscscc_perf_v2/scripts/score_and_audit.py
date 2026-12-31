"""Official NSCSCC nscscc_perf_v2 40:60 weighted geometric-mean scoring.

Formula:
    S = (GM_Short14 ** w_short) * (GM_Long6 ** w_long)   (default: w_short=0.4, w_long=0.6)
where GM_Short14 and GM_Long6 are the geometric-mean speedups (soc_count wall-time ratio)
of the 14 short micro-benchmarks and 6 long real-world applications relative to the
reference baseline core (default: OpenLA500). With default 40:60 weighting, each short
workload carries 2.86% weight and each long workload carries 10.00% weight.

Qualification: all 20 workloads must pass self-checks (flag == 1).
"""

import argparse
import csv
import json
import math
from pathlib import Path

SHORT_14 = [
    "nsichneu", "slre", "huffbench", "json_parser", "coremark",
    "bigint", "chacha20", "stream", "rbtree", "lz",
    "gemm", "ntt", "stencil", "cholesky",
]
LONG_6 = ["sqlite", "tcc", "bzip2", "picosat", "libtommath", "kissfft"]
WORKLOADS_20 = SHORT_14 + LONG_6


def load_csv(path: Path) -> dict[str, dict]:
    rows = {}
    with path.open("r", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            name = r["image"]
            if name in WORKLOADS_20:
                rows[name] = {
                    "flag": int(r["flag"]),
                    "cpu_count_64": int(r["cpu_count_64"]),
                    "soc_count_64": int(r["soc_count_64"]),
                    "soc_sec": float(r["soc_sec"]),
                }
    return rows


def geomean(vals: list[float]) -> float:
    return math.exp(sum(math.log(v) for v in vals) / len(vals))


def evaluate_team(name: str, base: dict, team: dict,
                  w_short: float = 0.4, w_long: float = 0.6) -> dict:
    passed = sum(1 for w in WORKLOADS_20 if w in team and team[w]["flag"] == 1)
    qualified = (passed == len(WORKLOADS_20))

    if not qualified:
        return {
            "team": name,
            "qualified": False,
            "pass_count": passed,
            "short14_soc": None,
            "long6_soc": None,
            "score_4060": None,
            "ipc_4060": None,
            "status": "DISQUALIFIED",
        }

    r_soc_short = [base[w]["soc_sec"] / team[w]["soc_sec"] for w in SHORT_14]
    r_soc_long = [base[w]["soc_sec"] / team[w]["soc_sec"] for w in LONG_6]
    r_cpu_short = [base[w]["cpu_count_64"] / team[w]["cpu_count_64"] for w in SHORT_14]
    r_cpu_long = [base[w]["cpu_count_64"] / team[w]["cpu_count_64"] for w in LONG_6]

    short14_soc = geomean(r_soc_short)
    long6_soc = geomean(r_soc_long)
    score_4060 = (short14_soc ** w_short) * (long6_soc ** w_long)
    ipc_4060 = (geomean(r_cpu_short) ** w_short) * (geomean(r_cpu_long) ** w_long)

    return {
        "team": name,
        "qualified": True,
        "pass_count": passed,
        "short14_soc": round(short14_soc, 3),
        "long6_soc": round(long6_soc, 3),
        "score_4060": round(score_4060, 3),
        "ipc_4060": round(ipc_4060, 3),
        "status": "PASS",
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", type=Path, required=True, help="Baseline CSV (default: OpenLA500)")
    ap.add_argument("--team", action="append", required=True,
                    help="Team entry formatted as NAME:CSV")
    ap.add_argument("--w-short", type=float, default=0.4, help="Weight for 14 short workloads (default: 0.4)")
    ap.add_argument("--w-long", type=float, default=0.6, help="Weight for 6 long workloads (default: 0.6)")
    ap.add_argument("--out-json", type=Path, default=None)
    args = ap.parse_args()

    if abs((args.w_short + args.w_long) - 1.0) >= 1e-6:
        raise ValueError(f"--w-short ({args.w_short}) + --w-long ({args.w_long}) must equal 1.0")

    base = load_csv(args.base)

    results = []
    for spec in args.team:
        parts = spec.split(":", 1)
        if len(parts) != 2:
            raise ValueError(f"Invalid --team format (expected NAME:CSV): {spec}")
        tname, p_csv = parts[0], Path(parts[1])
        results.append(evaluate_team(
            tname, base, load_csv(p_csv),
            w_short=args.w_short, w_long=args.w_long,
        ))

    qualified = sorted([r for r in results if r["qualified"]], key=lambda r: -r["score_4060"])
    for idx, r in enumerate(qualified, 1):
        r["rank"] = idx
    for r in results:
        if not r["qualified"]:
            r["rank"] = None

    print("| Rank | Team | Pass | Short14 | Long6 | Score (40:60) | IPC (40:60) | Status |")
    print("| :---: | --- | :---: | :---: | :---: | :---: | :---: | :---: |")
    for r in qualified + [x for x in results if not x["qualified"]]:
        rk = f"#{r['rank']}" if r["rank"] else "DQ"
        s14 = f"{r['short14_soc']:.3f}x" if r["short14_soc"] is not None else "—"
        l6 = f"{r['long6_soc']:.3f}x" if r["long6_soc"] is not None else "—"
        sc = f"{r['score_4060']:.3f}x" if r["score_4060"] is not None else "—"
        ic = f"{r['ipc_4060']:.3f}x" if r["ipc_4060"] is not None else "—"
        print(f"| {rk} | {r['team']} | {r['pass_count']}/20 | {s14} | {l6} | {sc} | {ic} | {r['status']} |")

    if args.out_json:
        args.out_json.parent.mkdir(parents=True, exist_ok=True)
        args.out_json.write_text(json.dumps({"results": results}, indent=2, ensure_ascii=False), encoding="utf-8")


if __name__ == "__main__":
    main()
