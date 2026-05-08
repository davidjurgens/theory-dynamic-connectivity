"""Convenience: regenerate every committed figure from results/."""
from __future__ import annotations
import runpy
from pathlib import Path

HERE = Path(__file__).parent
for script in ["plot_update_time.py", "plot_query_time.py",
               "plot_phi_sensitivity.py", "plot_update_vs_edges.py"]:
    print(f"--- {script} ---")
    runpy.run_path(str(HERE / script), run_name="__main__")
