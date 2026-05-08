#pragma once

#include <cstdint>
#include <vector>

namespace dyncon {

// Standard disjoint-set union with path compression and union-by-rank.
// Used as a building block in HLT, the expander algorithm, and as a
// simple sanity-check structure in tests.
class UnionFind {
   public:
    explicit UnionFind(std::int32_t n) : par_(n), rank_(n, 0) {
        for (std::int32_t i = 0; i < n; ++i) par_[i] = i;
    }

    void reset(std::int32_t n) {
        par_.assign(n, 0);
        rank_.assign(n, 0);
        for (std::int32_t i = 0; i < n; ++i) par_[i] = i;
    }

    std::int32_t find(std::int32_t x) {
        // iterative two-pass path compression
        std::int32_t root = x;
        while (par_[root] != root) root = par_[root];
        while (par_[x] != root) {
            const std::int32_t nxt = par_[x];
            par_[x] = root;
            x = nxt;
        }
        return root;
    }

    bool unite(std::int32_t a, std::int32_t b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (rank_[a] < rank_[b]) std::swap(a, b);
        par_[b] = a;
        if (rank_[a] == rank_[b]) ++rank_[a];
        return true;
    }

    bool connected(std::int32_t a, std::int32_t b) {
        return find(a) == find(b);
    }

    std::int32_t size() const { return static_cast<std::int32_t>(par_.size()); }

   private:
    std::vector<std::int32_t> par_;
    std::vector<std::int32_t> rank_;
};

}  // namespace dyncon
