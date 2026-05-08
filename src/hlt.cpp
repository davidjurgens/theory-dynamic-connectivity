#include "hlt.h"

#include <algorithm>
#include <queue>

namespace dyncon {

HltAlgorithm::HltAlgorithm(Vertex n)
    : n_(n), forest_(n), tree_adj_(n), nontree_adj_(n) {}

void HltAlgorithm::add_tree_edge(Vertex u, Vertex v) {
    tree_adj_[u].insert(v);
    tree_adj_[v].insert(u);
    forest_.link(u, v);
    tree_edges_.insert(Edge(u, v));
}

void HltAlgorithm::add_nontree_edge(Vertex u, Vertex v) {
    nontree_adj_[u].insert(v);
    nontree_adj_[v].insert(u);
}

void HltAlgorithm::remove_tree_edge(Vertex u, Vertex v) {
    tree_adj_[u].erase(v);
    tree_adj_[v].erase(u);
    forest_.cut(u, v);
    tree_edges_.erase(Edge(u, v));
}

void HltAlgorithm::remove_nontree_edge(Vertex u, Vertex v) {
    nontree_adj_[u].erase(v);
    nontree_adj_[v].erase(u);
}

void HltAlgorithm::insert(Vertex u, Vertex v) {
    if (u == v) return;
    const Edge e(u, v);
    ++mult_[e];
    if (mult_[e] > 1) {
        // multi-edge: either side already represents the relationship
        return;
    }
    if (forest_.connected(u, v)) {
        add_nontree_edge(u, v);
    } else {
        add_tree_edge(u, v);
    }
}

void HltAlgorithm::erase(Vertex u, Vertex v) {
    if (u == v) return;
    const Edge e(u, v);
    auto it = mult_.find(e);
    if (it == mult_.end() || it->second <= 0) return;
    if (--it->second > 0) return;
    mult_.erase(it);

    const bool was_tree = tree_edges_.count(e) > 0;
    if (!was_tree) {
        remove_nontree_edge(u, v);
        return;
    }
    remove_tree_edge(u, v);
    if (!find_replacement(u, v)) {
        // u and v are now in distinct components — that's fine, nothing to do
    }
}

bool HltAlgorithm::connected(Vertex u, Vertex v) {
    return forest_.connected(u, v);
}

bool HltAlgorithm::find_replacement(Vertex u, Vertex v) {
    // BFS the smaller of the two components in the spanning forest.
    // We discover the smaller side by simultaneously expanding from u and v
    // and stopping as soon as one side completes its frontier.

    std::vector<Vertex> visited_u, visited_v;
    std::vector<std::uint8_t> in_u(n_, 0), in_v(n_, 0);
    std::queue<Vertex> qu, qv;

    qu.push(u);
    qv.push(v);
    in_u[u] = 1;
    in_v[v] = 1;
    visited_u.push_back(u);
    visited_v.push_back(v);

    bool u_done = false, v_done = false;
    while (!u_done && !v_done) {
        if (!qu.empty()) {
            const Vertex x = qu.front(); qu.pop();
            for (Vertex y : tree_adj_[x]) {
                if (!in_u[y]) {
                    in_u[y] = 1;
                    visited_u.push_back(y);
                    qu.push(y);
                }
            }
        } else {
            u_done = true;
            break;
        }
        if (!qv.empty()) {
            const Vertex x = qv.front(); qv.pop();
            for (Vertex y : tree_adj_[x]) {
                if (!in_v[y]) {
                    in_v[y] = 1;
                    visited_v.push_back(y);
                    qv.push(y);
                }
            }
        } else {
            v_done = true;
            break;
        }
    }

    const std::vector<Vertex>* smaller =
        (visited_u.size() <= visited_v.size()) ? &visited_u : &visited_v;
    const std::vector<std::uint8_t>* mask =
        (visited_u.size() <= visited_v.size()) ? &in_u : &in_v;

    // Scan non-tree edges incident to the smaller side; the first one with
    // an endpoint outside the side is our replacement.
    for (Vertex x : *smaller) {
        for (Vertex y : nontree_adj_[x]) {
            if (!(*mask)[y]) {
                remove_nontree_edge(x, y);
                add_tree_edge(x, y);
                return true;
            }
        }
    }
    return false;
}

}  // namespace dyncon
