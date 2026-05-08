#pragma once

#include <cstdint>
#include <utility>
#include <vector>

namespace dyncon {

using Vertex = std::int32_t;
using EdgeId = std::int64_t;

struct Edge {
    Vertex u;
    Vertex v;
    Edge() : u(-1), v(-1) {}
    Edge(Vertex a, Vertex b) : u(a < b ? a : b), v(a < b ? b : a) {}
    bool operator==(const Edge& o) const { return u == o.u && v == o.v; }
    bool operator<(const Edge& o) const {
        return u != o.u ? u < o.u : v < o.v;
    }
};

struct EdgeHash {
    std::size_t operator()(const Edge& e) const noexcept {
        // splitmix64 mix
        std::uint64_t x =
            (static_cast<std::uint64_t>(static_cast<std::uint32_t>(e.u)) << 32)
            ^ static_cast<std::uint32_t>(e.v);
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x ^= (x >> 31);
        return static_cast<std::size_t>(x);
    }
};

enum class OpKind : std::uint8_t {
    Insert,
    Delete,
    Query,
};

struct Operation {
    OpKind kind;
    Vertex u;
    Vertex v;
    std::int64_t index;  // 0-based op index in the workload (skipping comments)
};

}  // namespace dyncon
