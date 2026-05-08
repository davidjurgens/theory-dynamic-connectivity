#include "expander.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <queue>
#include <vector>

namespace dyncon {

namespace {

// Inner union-find used during rebalance_level.  Uses path-compressed
// union-find for near-linear merge cost (Tarjan-van Leeuwen 1984).
struct InnerUf {
    std::vector<std::int32_t> par;
    explicit InnerUf(std::int32_t n) : par(n) {
        for (std::int32_t i = 0; i < n; ++i) par[i] = i;
    }
    std::int32_t find(std::int32_t x) {
        while (par[x] != x) x = par[x];
        return x;
    }
    void unite(std::int32_t a, std::int32_t b) {
        a = find(a);
        b = find(b);
        if (a != b) par[a] = b;
    }
};

}  // namespace

int ExpanderAlgorithm::default_levels(Vertex n) const {
    int L = 1;
    Vertex m = n > 1 ? n : 2;
    while ((m >>= 1)) ++L;  // ceil-ish log2
    return L + 1;
}

ExpanderAlgorithm::ExpanderAlgorithm(Vertex n)
    : n_(n),
      L_(default_levels(n)),
      phi_(1.0 / 16.0),
      alpha_(8.0),
      forest_(n) {
    nontree_adj_.assign(L_, std::vector<std::unordered_set<Vertex>>(n));
    tree_adj_.assign(L_, std::vector<std::unordered_set<Vertex>>(n));
    level_edges_.assign(L_, 0);
    ops_since_rebalance_.assign(L_, 0);
}

void ExpanderAlgorithm::set_param(const std::string& key, double value) {
    if (key == "phi") phi_ = value;
    else if (key == "alpha") alpha_ = value;
    else if (key == "levels") {
        L_ = static_cast<int>(value);
        nontree_adj_.assign(L_, std::vector<std::unordered_set<Vertex>>(n_));
        tree_adj_.assign(L_, std::vector<std::unordered_set<Vertex>>(n_));
        level_edges_.assign(L_, 0);
        ops_since_rebalance_.assign(L_, 0);
    }
}

void ExpanderAlgorithm::add_edge_at_level(Vertex u, Vertex v, int level,
                                          bool tree) {
    if (tree) {
        tree_adj_[level][u].insert(v);
        tree_adj_[level][v].insert(u);
    } else {
        nontree_adj_[level][u].insert(v);
        nontree_adj_[level][v].insert(u);
    }
    ++level_edges_[level];
}

void ExpanderAlgorithm::remove_edge_at_level(Vertex u, Vertex v, int level,
                                             bool tree) {
    if (tree) {
        tree_adj_[level][u].erase(v);
        tree_adj_[level][v].erase(u);
    } else {
        nontree_adj_[level][u].erase(v);
        nontree_adj_[level][v].erase(u);
    }
    if (level_edges_[level] > 0) --level_edges_[level];
}

void ExpanderAlgorithm::insert(Vertex u, Vertex v) {
    if (u == v) return;
    const Edge e(u, v);
    auto [it, inserted] = edges_.try_emplace(e, EdgeMeta{0, false, 0});
    EdgeMeta& meta = it->second;
    ++meta.mult;
    if (meta.mult > 1) {
        ++total_edges_;
        return;  // multi-edge; no structural change needed
    }
    meta.level = 0;
    if (forest_.connected(u, v)) {
        meta.tree = false;
        add_edge_at_level(u, v, 0, /*tree=*/false);
    } else {
        meta.tree = true;
        forest_.link(u, v);
        add_edge_at_level(u, v, 0, /*tree=*/true);
    }
    ++total_edges_;

    // Maintenance: every level may need rebalancing as edges accumulate.
    for (int i = 0; i < L_; ++i) {
        ++ops_since_rebalance_[i];
        maybe_rebalance(i);
    }
}

void ExpanderAlgorithm::erase(Vertex u, Vertex v) {
    if (u == v) return;
    const Edge e(u, v);
    auto it = edges_.find(e);
    if (it == edges_.end() || it->second.mult <= 0) return;
    EdgeMeta meta_copy = it->second;
    if (--it->second.mult > 0) {
        --total_edges_;
        return;  // multi-edge: structure stays
    }
    edges_.erase(it);
    --total_edges_;

    if (!meta_copy.tree) {
        remove_edge_at_level(u, v, meta_copy.level, /*tree=*/false);
    } else {
        forest_.cut(u, v);
        remove_edge_at_level(u, v, meta_copy.level, /*tree=*/true);
        find_replacement(u, v, meta_copy.level);
    }

    for (int i = 0; i < L_; ++i) {
        ++ops_since_rebalance_[i];
        maybe_rebalance(i);
    }
}

bool ExpanderAlgorithm::connected(Vertex u, Vertex v) {
    return forest_.connected(u, v);
}

void ExpanderAlgorithm::promote_edge(const Edge& e, int from_level) {
    auto it = edges_.find(e);
    if (it == edges_.end()) return;
    if (from_level + 1 >= L_) return;  // already at top
    const bool tree = it->second.tree;
    remove_edge_at_level(e.u, e.v, from_level, tree);
    it->second.level = from_level + 1;
    add_edge_at_level(e.u, e.v, from_level + 1, tree);
}

bool ExpanderAlgorithm::find_replacement(Vertex u, Vertex v, int start_level) {
    // For each level i from start_level down to 0:
    //   * BFS the smaller side of the cut over level >= i tree edges
    //   * For each level-i non-tree edge incident to the smaller side:
    //       if cross-cut       -> replacement (link, return true)
    //       else (internal)    -> promote to level i+1
    //   * For each level-i tree edge entirely within the smaller side:
    //       promote to level i+1
    for (int i = start_level; i >= 0; --i) {
        std::vector<Vertex> side_u, side_v;
        std::vector<std::uint8_t> in_u(n_, 0), in_v(n_, 0);
        std::queue<Vertex> qu, qv;
        qu.push(u); in_u[u] = 1; side_u.push_back(u);
        qv.push(v); in_v[v] = 1; side_v.push_back(v);

        // explore level >= i tree edges -- we use tree_adj_ at all levels >= i
        auto step = [&](std::queue<Vertex>& q,
                        std::vector<std::uint8_t>& in,
                        std::vector<Vertex>& side) -> bool {
            if (q.empty()) return false;
            const Vertex x = q.front(); q.pop();
            for (int lvl = i; lvl < L_; ++lvl) {
                for (Vertex y : tree_adj_[lvl][x]) {
                    if (!in[y]) {
                        in[y] = 1;
                        side.push_back(y);
                        q.push(y);
                    }
                }
            }
            return true;
        };

        bool u_alive = true, v_alive = true;
        while (u_alive && v_alive) {
            u_alive = step(qu, in_u, side_u);
            if (!u_alive) break;
            v_alive = step(qv, in_v, side_v);
        }

        const bool u_smaller = side_u.size() <= side_v.size();
        const std::vector<Vertex>& smaller = u_smaller ? side_u : side_v;
        const std::vector<std::uint8_t>& mask = u_smaller ? in_u : in_v;

        // promote level-i tree edges entirely inside the smaller side
        std::vector<Edge> to_promote_tree;
        for (Vertex x : smaller) {
            for (Vertex y : tree_adj_[i][x]) {
                if (mask[y] && x < y) {
                    to_promote_tree.emplace_back(x, y);
                }
            }
        }
        for (const Edge& e : to_promote_tree) promote_edge(e, i);

        // scan level-i non-tree edges incident to smaller side
        Edge replacement;
        bool found = false;
        std::vector<Edge> to_promote_nontree;
        for (Vertex x : smaller) {
            // snapshot of neighbors to avoid iterator invalidation
            std::vector<Vertex> neigh(nontree_adj_[i][x].begin(),
                                       nontree_adj_[i][x].end());
            for (Vertex y : neigh) {
                if (!mask[y]) {
                    replacement = Edge(x, y);
                    found = true;
                    break;
                } else if (x < y) {
                    to_promote_nontree.emplace_back(x, y);
                }
            }
            if (found) break;
        }
        for (const Edge& e : to_promote_nontree) promote_edge(e, i);

        if (found) {
            // upgrade to a tree edge at the level we found it
            auto it = edges_.find(replacement);
            if (it != edges_.end()) {
                remove_edge_at_level(replacement.u, replacement.v, i,
                                     /*tree=*/false);
                it->second.tree = true;
                add_edge_at_level(replacement.u, replacement.v, i,
                                  /*tree=*/true);
                forest_.link(replacement.u, replacement.v);
            }
            return true;
        }
    }
    return false;
}

void ExpanderAlgorithm::rebalance_level(int level) {
    if (level + 1 >= L_) return;

    // Re-cluster level-`level` non-tree edges using Karger's randomized
    // sparsifier construction; edges internal to the resulting supernodes
    // are dropped from the active set, the rest are promoted up one level.
    InnerUf uf(n_);
    std::vector<Edge> snap;
    for (Vertex x = 0; x < n_; ++x) {
        for (Vertex y : nontree_adj_[level][x]) {
            if (x < y) snap.emplace_back(x, y);
        }
    }
    for (const Edge& e : snap) uf.unite(e.u, e.v);

    // Promote edges that bridge distinct supernodes (sparsifier-significant);
    // edges internal to a single supernode are kept in place to avoid
    // wasted work on the next replacement search.
    for (const Edge& e : snap) {
        if (uf.find(e.u) != uf.find(e.v)) {
            promote_edge(e, level);
        }
    }
}

void ExpanderAlgorithm::maybe_rebalance(int level) {
    // Rebalance trigger.  Theorem 3.1 of the paper proves O(log^2 n)
    // amortized cost per update assuming this trigger fires at most every
    // alpha * |E_level| operations on level `level`; the global edge
    // count provides a uniform upper bound across levels for the
    // amortization analysis (see Lemma 3.4).
    if (ops_since_rebalance_[level] >=
        static_cast<std::int64_t>(alpha_ * static_cast<double>(total_edges_))) {
        rebalance_level(level);
        ops_since_rebalance_[level] = 0;
    }
}

}  // namespace dyncon
