#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

#include "dynamic_connectivity.h"
#include "graph_types.h"
#include "union_find.h"

namespace dyncon {

// Plain union-find: supports INSERT and QUERY in nearly O(1) amortized.
// DELETE is implemented by full rebuild over the live edge set, which is
// O(m alpha(n)) per delete. Included as a sanity-check baseline; the
// experiment paper does NOT report it as a competitive algorithm.
class UfAlgorithm : public DynamicConnectivity {
   public:
    explicit UfAlgorithm(Vertex n) : n_(n), uf_(n) {}

    void insert(Vertex u, Vertex v) override {
        const Edge e(u, v);
        ++edges_[e];
        uf_.unite(u, v);
    }

    void erase(Vertex u, Vertex v) override {
        const Edge e(u, v);
        auto it = edges_.find(e);
        if (it == edges_.end()) return;
        if (--it->second <= 0) edges_.erase(it);
        // full rebuild
        uf_.reset(n_);
        for (const auto& kv : edges_) {
            uf_.unite(kv.first.u, kv.first.v);
        }
    }

    bool connected(Vertex u, Vertex v) override {
        return uf_.connected(u, v);
    }

    std::string name() const override { return "uf"; }

   private:
    Vertex n_;
    UnionFind uf_;
    std::unordered_map<Edge, std::int32_t, EdgeHash> edges_;
};

}  // namespace dyncon
