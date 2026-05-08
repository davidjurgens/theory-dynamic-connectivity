#pragma once

#include <cstdint>
#include <vector>

namespace dyncon {

// Splay-tree based Link-Cut Tree (Sleator-Tarjan), supporting:
//   * link(u, v):       attach edge between two nodes in different trees
//   * cut(u, v):        remove an existing edge between u and v
//   * connected(u, v):  test if u and v are in the same tree
//
// The forest is unrooted; we re-root by reversing splay-tree paths.
// Tree-edges are tracked with an auxiliary count for the dynamic-connectivity
// caller (HLT) to differentiate tree vs non-tree edges.
class LinkCutTree {
   public:
    explicit LinkCutTree(std::int32_t n)
        : par_(n, -1), ch_{std::vector<std::int32_t>(n, -1),
                           std::vector<std::int32_t>(n, -1)},
          rev_(n, 0) {}

    bool connected(std::int32_t u, std::int32_t v) {
        if (u == v) return true;
        access(u);
        access(v);
        return par_[u] != -1 || u == find_root(v);
    }

    void link(std::int32_t u, std::int32_t v) {
        make_root(u);
        access(v);
        par_[u] = v;
    }

    void cut(std::int32_t u, std::int32_t v) {
        make_root(u);
        access(v);
        // After access(v), u should be the immediate left child of v
        // in the auxiliary splay tree, with no right child.
        if (ch_[0][v] == u && ch_[1][u] == -1) {
            ch_[0][v] = -1;
            par_[u] = -1;
        }
    }

   private:
    std::vector<std::int32_t> par_;
    std::vector<std::int32_t> ch_[2];  // left, right children
    std::vector<std::uint8_t> rev_;

    bool is_root(std::int32_t x) const {
        const std::int32_t p = par_[x];
        return p == -1 || (ch_[0][p] != x && ch_[1][p] != x);
    }

    void push(std::int32_t x) {
        if (rev_[x]) {
            std::swap(ch_[0][x], ch_[1][x]);
            if (ch_[0][x] != -1) rev_[ch_[0][x]] ^= 1;
            if (ch_[1][x] != -1) rev_[ch_[1][x]] ^= 1;
            rev_[x] = 0;
        }
    }

    void rotate(std::int32_t x) {
        const std::int32_t p = par_[x];
        const std::int32_t g = par_[p];
        const int dir = (ch_[1][p] == x) ? 1 : 0;
        const std::int32_t b = ch_[1 - dir][x];
        if (!is_root(p)) {
            ch_[(ch_[1][g] == p) ? 1 : 0][g] = x;
        }
        par_[x] = g;
        ch_[1 - dir][x] = p;
        par_[p] = x;
        ch_[dir][p] = b;
        if (b != -1) par_[b] = p;
    }

    void splay(std::int32_t x) {
        // gather chain of ancestors and push reversal flags top-down
        static thread_local std::vector<std::int32_t> stk;
        stk.clear();
        stk.push_back(x);
        for (std::int32_t y = x; !is_root(y); y = par_[y]) stk.push_back(par_[y]);
        for (auto it = stk.rbegin(); it != stk.rend(); ++it) push(*it);

        while (!is_root(x)) {
            const std::int32_t p = par_[x];
            if (!is_root(p)) {
                const bool zigzig = (ch_[0][par_[p]] == p) == (ch_[0][p] == x);
                rotate(zigzig ? p : x);
            }
            rotate(x);
        }
    }

    std::int32_t access(std::int32_t x) {
        std::int32_t last = -1;
        for (std::int32_t y = x; y != -1; y = par_[y]) {
            splay(y);
            ch_[1][y] = last;
            last = y;
        }
        splay(x);
        return last;
    }

    void make_root(std::int32_t x) {
        access(x);
        rev_[x] ^= 1;
        push(x);
    }

    std::int32_t find_root(std::int32_t x) {
        access(x);
        while (ch_[0][x] != -1) {
            push(x);
            x = ch_[0][x];
        }
        splay(x);
        return x;
    }
};

}  // namespace dyncon
