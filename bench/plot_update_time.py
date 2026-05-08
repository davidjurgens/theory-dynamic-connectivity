"""Figure 1: mean insert/delete latency vs n on Erdős-Rényi workloads."""
from __future__ import annotations
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd
from pathlib import Path as _Path  # alias to avoid shadowing top-level Path

REPO = Path(__file__).resolve().parent.parent
RESULTS = REPO / "results"
FIGURES = REPO / "figures"


def main() -> None:
    df = pd.read_csv(RESULTS / "summary.csv")
    df["wname"] = df["workload"].apply(lambda p: Path(p).stem)
    df = df[df["wname"].str.startswith("er_n")]
    df["upd_mean_ns"] = (df["insert_mean_ns"] + df["delete_mean_ns"]) / 2.0

    # only the default-parameter rows (phi/alpha/levels = -1)
    df = df[(df["phi"] == -1) & (df["alpha"] == -1) & (df["levels"] == -1)]

    fig, ax = plt.subplots(figsize=(6.4, 4.4))
    for algo, color, marker in [("uf", "tab:gray", "s"),
                                ("hlt", "tab:blue", "o"),
                                ("expander", "tab:red", "^")]:
        sub = df[df["algorithm"] == algo].sort_values("n")
        if sub.empty:
            continue
        ax.plot(sub["n"], sub["upd_mean_ns"],
                color=color, marker=marker, label=algo, linewidth=1.6)

    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("n (vertices)")
    ax.set_ylabel("mean update latency (ns)")
    ax.set_title("Update latency vs graph size on ER workloads")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()
    fig.tight_layout()
    out = FIGURES / "fig1_update_time_vs_n.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=130)
    print("wrote", out)


if __name__ == "__main__":
    main()
