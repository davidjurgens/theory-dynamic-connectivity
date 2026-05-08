"""Sweep algorithms x workloads x phi for the expander study.

Reads workloads from data/, invokes ./bin/dyncon, and writes a long-format
summary CSV plus per-operation traces under results/.
"""
from __future__ import annotations
import argparse
import os
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
BIN = REPO / "bin" / "dyncon"
DATA = REPO / "data"
RESULTS = REPO / "results"


def workload_truth(name: str) -> tuple[Path, Path | None]:
    w = DATA / f"{name}.workload"
    t = DATA / f"{name}.truth"
    return w, (t if t.exists() else None)


def run(algo: str, workload: str, *, phi: float | None = None,
        alpha: float | None = None, levels: int | None = None,
        per_op: Path | None = None, summary: Path | None = None) -> int:
    w, t = workload_truth(workload)
    cmd = [str(BIN), "--algo", algo, "--workload", str(w)]
    if t is not None:
        cmd += ["--validate", str(t)]
    if phi is not None:
        cmd += ["--phi", f"{phi}"]
    if alpha is not None:
        cmd += ["--alpha", f"{alpha}"]
    if levels is not None:
        cmd += ["--levels", f"{levels}"]
    if per_op is not None:
        per_op.parent.mkdir(parents=True, exist_ok=True)
        cmd += ["--out", str(per_op)]
    if summary is not None:
        summary.parent.mkdir(parents=True, exist_ok=True)
        cmd += ["--summary", str(summary)]
    print("$", " ".join(cmd), file=sys.stderr)
    return subprocess.call(cmd)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--quick", action="store_true",
                        help="run a fast subset of the sweep")
    args = parser.parse_args()

    if not BIN.exists():
        print("error: build the C++ binary first (run `make`)", file=sys.stderr)
        sys.exit(2)

    summary = RESULTS / "summary.csv"
    if summary.exists():
        summary.unlink()

    er_workloads = ["er_n1000_m5k", "er_n2000_m20k"]
    if not args.quick:
        er_workloads.append("er_n4000_m40k")

    other = ["ba_n2000", "planted_n2000"]
    if not args.quick:
        other.append("ba_n4000")

    # main sweep: each algorithm on each workload at default params
    for w in er_workloads + other:
        for algo in ["uf", "hlt", "expander"]:
            per_op = (RESULTS / "per_op" / f"{algo}__{w}.csv")
            run(algo, w, summary=summary, per_op=per_op)

    # phi sweep on a fixed workload (only meaningful for expander)
    for phi in [0.0625, 0.125, 0.25, 0.5]:
        run("expander", "er_n2000_m20k", phi=phi, summary=summary)

    # alpha sweep on a fixed workload
    for alpha in [2.0, 4.0, 8.0, 16.0]:
        run("expander", "er_n2000_m20k", alpha=alpha, summary=summary)

    print(f"\nwrote: {summary}", file=sys.stderr)


if __name__ == "__main__":
    main()
