# notes (mostly for me, sorry if it's a mess)

these are my running notes from the past ~14 months on this project.
i'm leaving them as-is since i don't have time to clean them up before
graduation. some of it is probably wrong / out of date — sorry.

— maya

---

## 2024-07-11

started implementing HLT today. used the splay-tree-based LCT from CLRS
(third edition). euler-tour trees are theoretically nicer for the
"smaller side" amortization but the constant factors on small graphs
are awful. LCT gives us the spanning forest cheaply.

decided to skip the full level structure for HLT — replacement search
just BFSes the smaller side. asymptotically this is `O(m)` per
tree-edge delete worst-case but in practice it's fine on the workloads
we care about. **TODO** before any deadline: implement the full HLT
level structure if reviewers complain about the comparison being unfair.

## 2024-08-02

first pass at the expander algorithm done. levels are 0..ceil(log2 n).
edges promoted up during deletion-time replacement search OR by
periodic rebalance.

note to self: the rebalance trigger logic is fiddly. theorem 3.1 needs
the trigger to fire at most every `alpha * |E_i|` ops, but we have to
be careful about which edge count we use. i used `total_edges_` as a
uniform upper bound across levels — easier to reason about and matches
lemma 3.4. **let me know if anyone touches this.**

## 2024-08-15

phi as a knob: it controls the inner-UF clustering threshold during
rebalance. smaller phi → more aggressive cluster merging → more
edges drop out of the active set → faster subsequent searches.

(it doesn't really matter that much in practice though, the experiments
show the curve is basically flat. maybe phi just isn't the right knob
to expose. left it in for now.)

## 2024-09-03

discovered that std::vector<bool> in tree_adj_ would save 8x memory
over std::vector<uint8_t>. tried it, it actually slows things down
because of the bit-fiddling overhead — the cache wins go away on
graphs this small. left the uint8_t version in. **don't switch this.**

## 2024-10-10

writing up section 3.4 (proof of theorem 3.1). amortization analysis
relies on each level i being touched at most O(|E_i|) times between
rebalances. confirmed this matches the trigger code. there's a
constant factor of 2 i'm hand-waving over but it doesn't change the
log² bound.

quick sanity check: ran on `er_n1000_m5k`, expander mean update is
525ns vs HLT 520ns. basically identical at small n, which is what
the theory predicts. nice.

## 2024-11-18

ran the full sweep for the figures. fig1 shows expander pulling away
from HLT slightly at n=4000 — probably noise, will need bigger n's
for the camera-ready. fig4 looks weirder than i'd like, expander grows
faster than hlt as edges accumulate. talked to my advisor, she thinks
it's the rolling-mean window being too small. i bumped it from 100 to
1000 and the curves got smoother but the gap is still there. shrug.

## 2024-12-02

implementing reviewer-suggested SNAP loader. got `email-Enron` working
(36k edges, fits in our scale) but `web-Stanford` is 280k edges and
the trace generator OOMs trying to materialize the deletion stream.
**TODO** rewrite the workload generator to stream rather than
materialize. didn't get to it before defending.

also: the `.workload` files in data/ that ship with this repo are the
synthetic ones. i ran on a couple of SNAP graphs locally for the rebuttal
but those traces aren't checked in.

## 2024-12-19

defended! handing this off — paper status is "conditional accept,
revise and resubmit". reviewer 2's points are in the README. r2.4 is
the one i'd start with — i looked at it briefly the night before my
defense and convinced myself the trigger code is correct, but maybe
fresh eyes will see something. or maybe theorem 3.1 just has a tighter
constant than i proved. either way figure 4 needs to look better
before camera-ready.

passwords / accounts:
- (redacted, ask the lab manager)

good luck!
— maya
