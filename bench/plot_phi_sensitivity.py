"""Figure 3: expander update latency as phi (conductance) varies."""
from __future__ import annotations
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

REPO = Path(__file__).resolve().parent.parent
RESULTS = REPO / "results"
FIGURES = REPO / "figures"


def main() -> None:
    df = pd.read_csv(RESULTS / "summary.csv")
    df = df[(df["algorithm"] == "expander") & (df["phi"] > 0) &
            (df["alpha"] == -1)]
    df = df.sort_values("phi")

    fig, ax = plt.subplots(figsize=(6.4, 4.4))
    ax.plot(df["phi"], df["insert_mean_ns"],
            "o-", color="tab:red", label="insert mean")
    ax.plot(df["phi"], df["delete_mean_ns"],
            "s-", color="tab:purple", label="delete mean")
    ax.plot(df["phi"], df["delete_p99_ns"],
            "^--", color="tab:orange", label="delete p99")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("phi (conductance threshold)")
    ax.set_ylabel("latency (ns)")
    ax.set_title("Expander sensitivity to phi (er_n2000_m20k)")
    ax.legend()
    ax.grid(True, which="both", alpha=0.3)
    fig.tight_layout()
    out = FIGURES / "fig3_phi_sensitivity.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=130)
    print("wrote", out)


if __name__ == "__main__":
    main()
