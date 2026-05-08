"""Figure 2: query latency by algorithm and workload model."""
from __future__ import annotations
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

REPO = Path(__file__).resolve().parent.parent
RESULTS = REPO / "results"
FIGURES = REPO / "figures"


def workload_model(w: str) -> str:
    name = Path(w).stem
    if name.startswith("er_"): return "ER"
    if name.startswith("ba_"): return "BA"
    if name.startswith("planted_"): return "planted"
    return "other"


def main() -> None:
    df = pd.read_csv(RESULTS / "summary.csv")
    df = df[(df["phi"] == -1) & (df["alpha"] == -1) & (df["levels"] == -1)]
    df["model"] = df["workload"].apply(workload_model)

    grouped = df.groupby(["model", "algorithm"])["query_mean_ns"].mean().reset_index()
    pivot = grouped.pivot(index="model", columns="algorithm",
                          values="query_mean_ns").fillna(0)

    fig, ax = plt.subplots(figsize=(6.4, 4.4))
    pivot.plot.bar(ax=ax, color={"uf": "tab:gray", "hlt": "tab:blue",
                                  "expander": "tab:red"})
    ax.set_ylabel("mean query latency (ns)")
    ax.set_xlabel("workload model")
    ax.set_title("Query latency by algorithm")
    ax.legend(title="algorithm")
    ax.grid(True, axis="y", alpha=0.3)
    fig.tight_layout()
    out = FIGURES / "fig2_query_time.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=130)
    print("wrote", out)


if __name__ == "__main__":
    main()
