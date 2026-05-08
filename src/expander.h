#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "dynamic_connectivity.h"
#include "graph_types.h"
#include "link_cut_tree.h"

namespace dyncon {

// Expander-decomposition-based fully-dynamic connectivity.
//
// Maintains the spanning forest in a Link-Cut Tree and stratifies all
// non-tree edges into L = ceil(log2(n)) + 1 levels.  An edge starts at
// level 0 and is promoted to higher levels during deletion-time
// replacement-edge searches and during periodic per-level rebalances
// motivated by the expander-decomposition framework of Saranurak &
// Wang (2019) and follow-ups.
//
// Theorem 3.1 in the accompanying paper claims O(log^2 n) amortized
// cost per update, conditional on each level i being rebalanced no more
// than once per Theta(|E_i|) operations.
class ExpanderAlgorithm : public DynamicConnectivity {
   public:
    explicit ExpanderAlgorithm(Vertex n);

    void insert(Vertex u, Vertex v) override;
    void erase(Vertex u, Vertex v) override;
    bool connected(Vertex u, Vertex v) override;

    std::string name() const override { return "expander"; }

    // Tunable knobs:
    //   "phi"   in (0, 1]   conductance threshold for cluster rebuilds
    //   "alpha" >= 1        amortization slack for rebalance trigger
    //   "levels" >= 1       override of L (otherwise ceil(log2 n) + 1)
    void set_param(const std::string& key, double value) override;

   private:
    Vertex n_;
    int L_;
    double phi_;
    double alpha_;

    LinkCutTree forest_;

    // edge metadata
    struct EdgeMeta {
        std::int32_t level;
        bool tree;
        std::int32_t mult;  // multiplicity (handles INSERT-after-DELETE-of-same)
    };
    std::unordered_map<Edge, EdgeMeta, EdgeHash> edges_;

    // per-level non-tree adjacency (vertex -> set of neighbors of an
    // edge at that level)
    std::vector<std::vector<std::unordered_set<Vertex>>> nontree_adj_;

    // per-level tree adjacency: for replacement search restricted to
    // edges of level >= i, we need to know which neighbors are tree-
    // connected at each level
    std::vector<std::vector<std::unordered_set<Vertex>>> tree_adj_;

    // per-level edge counts (tree + non-tree at exactly that level)
    std::vector<std::int64_t> level_edges_;

    // total edges in the structure (sum of multiplicities)
    std::int64_t total_edges_ = 0;

    // per-level operation counters for rebalance triggering
    std::vector<std::int64_t> ops_since_rebalance_;

    // ------- core helpers -------
    int default_levels(Vertex n) const;
    void add_edge_at_level(Vertex u, Vertex v, int level, bool tree);
    void remove_edge_at_level(Vertex u, Vertex v, int level, bool tree);
    void promote_edge(const Edge& e, int from_level);

    // Replacement-search routine.  Returns true iff a replacement edge
    // was found (and promoted).  Searches starting at start_level and
    // walks down to 0; at each level i it BFS-explores the smaller of
    // the two cut sides over level-i tree edges (a la HLT).
    bool find_replacement(Vertex u, Vertex v, int start_level);

    // Per-level rebalance.  Re-clusters level-i non-tree edges into a
    // sparser "expander skeleton" that future replacement searches can
    // probe more quickly.  Implementation: gather all level-i non-tree
    // edges, run an inner union-find to identify supernodes, drop edges
    // internal to supernodes, promote the rest to level i+1.
    void rebalance_level(int level);
    void maybe_rebalance(int level);
};

}  // namespace dyncon
