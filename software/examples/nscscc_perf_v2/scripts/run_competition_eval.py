"""End-to-end NSCSCC nscscc_perf_v2 evaluation runner (FPGA run -> 40:60 scoring)."""

import argparse
from pathlib import Path
import subprocess
import sys


def run_vivado(vivado: str, tcl: Path, bit: Path, ltx: Path, manifest: Path, out_csv: Path, cpu_mhz: float):
    out_csv.parent.mkdir(parents=True, exist_ok=True)
    cmd = [
        vivado, "-mode", "batch", "-nojournal", "-nolog",
        "-source", str(tcl),
        "-tclargs", str(bit), str(ltx), str(manifest), str(out_csv), f"{cpu_mhz:.3f}",
    ]
    print(f"[RUN] {' '.join(cmd)}", flush=True)
    res = subprocess.run(cmd)
    if res.returncode != 0:
        raise RuntimeError(f"Vivado run failed (rc={res.returncode}): {out_csv}")


def main():
    here = Path(__file__).resolve().parent
    repo_root = here.parents[3]

    ap = argparse.ArgumentParser()
    ap.add_argument("--team", required=True, help="Team name")
    ap.add_argument("--bit", type=Path, required=True, help="Team FPGA bitstream (.bit)")
    ap.add_argument("--ltx", type=Path, required=True, help="Team debug probes (.ltx)")
    ap.add_argument("--cpu-mhz", type=float, required=True, help="Timing-closed CPU frequency (MHz)")
    ap.add_argument("--base", type=Path, required=True, help="Baseline CSV (default: OpenLA500)")
    ap.add_argument("--out-dir", type=Path, default=repo_root / "eval_out")
    ap.add_argument("--vivado", default="vivado")
    args = ap.parse_args()

    tcl = repo_root / "fpga/nscscc-team/run_vivado/run_bench_v2.tcl"
    manifest = here.parent / "manifests/public_inputA.tsv"
    csv_out = args.out_dir / f"{args.team}_public.csv"

    print(f"=== Phase 1: nscscc_perf_v2 FPGA Evaluation ({args.team}) ===", flush=True)
    run_vivado(args.vivado, tcl, args.bit, args.ltx, manifest, csv_out, args.cpu_mhz)

    print(f"=== Phase 2: 40:60 Weighted Geometric-Mean Scoring ({args.team}) ===", flush=True)
    score_script = here / "score_and_audit.py"
    subprocess.run([
        sys.executable, str(score_script),
        "--base", str(args.base),
        "--team", f"{args.team}:{csv_out}",
        "--out-json", str(args.out_dir / f"{args.team}_score.json"),
    ], check=True)


if __name__ == "__main__":
    main()
