"""Figure 4: expander mean update time vs cumulative edge count over the
trace, on er_n4000_m40k.  Also overlays HLT for reference.

This is the figure cited by Reviewer 2 as evidence that the implementation
does not realize the polylogarithmic bound proved in Theorem 3.1.
"""
from __future__ import annotations
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

REPO = Path(__file__).resolve().parent.parent
RESULTS = REPO / "results"
FIGURES = REPO / "figures"


def rolling_mean(s: pd.Series, w: int) -> pd.Series:
    return s.rolling(window=w, min_periods=max(1, w // 4)).mean()


def main() -> None:
    target = "er_n4000_m40k"
    fig, ax = plt.subplots(figsize=(6.4, 4.4))
    for algo, color, label in [("hlt", "tab:blue", "HLT"),
                               ("expander", "tab:red", "Expander (ours)")]:
        path = RESULTS / "per_op" / f"{algo}__{target}.csv"
        if not path.exists():
            continue
        df = pd.read_csv(path)
        upd = df[df["op_kind"].isin(["INSERT", "DELETE"])].reset_index(drop=True)
        upd["edge_count"] = upd["op_kind"].apply(
            lambda k: 1 if k == "INSERT" else -1).cumsum().clip(lower=0)
        upd["smoothed_ns"] = rolling_mean(upd["latency_ns"], 1000)
        ax.plot(upd["edge_count"], upd["smoothed_ns"],
                color=color, linewidth=1.4, label=label)

    ax.set_xlabel("edges currently in the structure")
    ax.set_ylabel("mean update latency (ns), rolling 1k window")
    ax.set_title(f"Update latency vs live edge count on {target}")
    ax.legend()
    ax.grid(True, alpha=0.3)
    fig.tight_layout()
    out = FIGURES / "fig4_update_time_vs_edges.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=130)
    print("wrote", out)


if __name__ == "__main__":
    main()
