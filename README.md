# An Experimental Study of Expander-Decomposition-Based Fully-Dynamic Connectivity

This repository accompanies our submission

> *Engineering Expander-Decomposition-Based Fully-Dynamic Connectivity:
> An Experimental Study*
> M. Chen, R. Saroyan, A. P. Whitfield (under review)

We empirically evaluate a simplified expander-decomposition-based dynamic
connectivity structure against the canonical Holm–Lichtenberg–Thorup (HLT)
algorithm and a naive union-find rebuild baseline. The central claim of
the paper is that the expander-based variant achieves polylogarithmic
amortized update time on practical workloads — including dense
Erdős–Rényi graphs, scale-free Barabási–Albert graphs, and graphs with
planted community structure — while matching HLT on query latency.

## Problem setting

A *fully-dynamic connectivity* data structure maintains an undirected
graph under three operations:

* `INSERT(u, v)` — add an edge (multi-edges are tolerated)
* `DELETE(u, v)` — remove a previously-inserted edge
* `QUERY(u, v)`  — return whether `u` and `v` are in the same connected
  component

The classical HLT algorithm achieves `O(log² n)` amortized cost per
update and `O(log n / log log n)` per query. Recent work on expander
decomposition (Saranurak & Wang, 2019; Bernstein, Probst-Gutenberg &
Saranurak, 2020) suggests that maintaining a hierarchy of
near-expanding clusters can sharpen these bounds to `O(log² n)` or
better with concrete leading constants. We test whether those
theoretical wins translate into wall-clock improvements on the kinds
of graph streams that arise in social network analysis, web-graph
crawl maintenance, and incremental SAT-instance simplification.

## Algorithms

| name        | description                                                       |
| ----------- | ----------------------------------------------------------------- |
| `uf`        | Plain disjoint-set union; `DELETE` triggers a full rebuild.       |
| `hlt`       | Simplified HLT: spanning forest in a Link-Cut Tree plus per-vertex non-tree adjacency; replacement search by BFS over the smaller component. |
| `expander`  | The proposed structure: spanning forest plus a `O(log n)`-level hierarchy of non-tree edges with periodic rebalancing. |

## Workloads

All workloads are committed under `data/` as plain-text edge-stream
files. Each file's first line is a `# header` recording `n`, the
seed, and the model. The file body lists one operation per line in
the form `INSERT u v`, `DELETE u v`, or `QUERY u v`.

| name                  | model         | n     | initial m | total ops |
| --------------------- | ------------- | ----- | --------- | --------- |
| `validation_small`    | ER            |    20 |        15 |        80 |
| `er_n1000_m5k`        | Erdős–Rényi   |  1000 |     5 000 |    20 000 |
| `er_n2000_m20k`       | Erdős–Rényi   |  2000 |    20 000 |    40 000 |
| `er_n4000_m40k`       | Erdős–Rényi   |  4000 |    40 000 |    60 000 |
| `ba_n2000`            | Barabási–Albert | 2000 |   ~8 000 |    30 000 |
| `ba_n4000`            | Barabási–Albert | 4000 |  ~16 000 |    50 000 |
| `planted_n2000`       | planted clusters | 2000 | ~10 000 |    30 000 |

Each `.workload` ships with a `.truth` file giving the correct
QUERY answers for a sample of operations (50 sampled queries on the
large workloads; *every* query for the `validation_small` workload).

## Hyperparameters

The expander algorithm exposes three knobs:

| key       | default        | meaning                                                                           |
| --------- | -------------- | --------------------------------------------------------------------------------- |
| `phi`     | `1/16`         | Conductance threshold used to decide which level-i edges form an expander cluster during rebalance. |
| `alpha`   | `8.0`          | Amortization slack on the rebalance trigger (see Theorem 3.1, Lemma 3.4).         |
| `levels`  | `ceil(log2 n) + 1` | Override of the number of edge levels in the hierarchy.                       |

The HLT and union-find baselines have no tunable knobs.

## Results

* `results/summary.csv` — one row per algorithm × workload × hyperparameter
  combination, with mean and p99 latencies broken down by operation kind.
* `results/per_op/` — per-operation latency traces for the two algorithms
  on the largest ER workload, used to render Figure 4.
* `figures/` — pre-rendered figures from a recent run.

  * `fig1_update_time_vs_n.png` — Figure 1, mean update latency vs `n` on
    ER workloads.
  * `fig2_query_time.png` — Figure 2, mean query latency by graph model.
  * `fig3_phi_sensitivity.png` — Figure 3, expander update latency as
    `phi` varies on `er_n2000_m20k`.
  * `fig4_update_time_vs_edges.png` — Figure 4, the figure cited by
    Reviewer 2 below: rolling-mean update latency vs the number of
    edges currently live in the structure.

## TODO — revisions for the camera-ready

The submission was conditionally accepted pending the following revisions.
Reviewer 2 was the most pointed; their comments (paraphrased) drive most
of the work that needs to happen before we resubmit.

- [ ] **R2.1** "The comparison to Euler-tour trees is missing — that is the
  textbook baseline for fully-dynamic connectivity. Without it the
  comparison feels cherry-picked. At the very least include a discussion
  of why Link-Cut Trees were chosen as the spanning-forest substrate."

- [ ] **R2.2** "Update time as a function of phi in Figure 3 is
  non-monotonic (delete p99 dips at phi=0.125 and rises again). This is
  unexpected — please explain, and consider sweeping phi at finer
  granularity around the dip."

- [ ] **R2.3** "Experiments are only on Erdős–Rényi, Barabási–Albert, and
  a synthetic planted-cluster generator. Real graphs (e.g. SNAP
  `email-Enron`, `web-Stanford`, `soc-LiveJournal`) have very different
  degree-distribution and community structure and should be tested before
  the headline claim of practical applicability is justified."

- [ ] **R2.4** "Theorem 3.1 promises amortized `O(log² n)` per update, but
  Figure 4 shows the expander variant's mean update time growing roughly
  linearly with the number of live edges, while HLT remains flat. Either
  the theorem does not apply to the implementation, or there is a bug.
  Please reconcile theory and experiment before resubmission."

## Repository layout

```
src/                  C++ implementation of all three algorithms + CLI
bench/                Python sweep driver and one plotting script per figure
data/                 committed synthetic workloads + ground-truth subsets
results/              committed CSVs from the most recent sweep
figures/              committed PNGs rendered from results/
NOTES.md              working notes inherited from the previous student
Makefile              builds bin/dyncon
requirements.txt      Python dependencies for the bench/ scripts
```
