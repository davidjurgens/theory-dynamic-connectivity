#pragma once

#include <memory>
#include <string>

#include "graph_types.h"

namespace dyncon {

// Abstract interface implemented by every dynamic-connectivity algorithm in
// this study. The runner invokes these methods uniformly so that algorithms
// can be swapped via a CLI flag.
class DynamicConnectivity {
   public:
    virtual ~DynamicConnectivity() = default;

    // Insert an undirected edge (u,v). Multi-edges are tolerated: the second
    // INSERT of an existing edge is a no-op for the connectivity structure
    // but is counted by the caller.
    virtual void insert(Vertex u, Vertex v) = 0;

    // Delete an existing edge (u,v). Caller guarantees the edge was inserted.
    virtual void erase(Vertex u, Vertex v) = 0;

    // True iff u and v are in the same connected component.
    virtual bool connected(Vertex u, Vertex v) = 0;

    virtual std::string name() const = 0;

    // Algorithm-specific tuning knob (e.g. expander phi). Default no-op.
    virtual void set_param(const std::string& /*key*/, double /*value*/) {}
};

// Factory: returns a fresh structure on n vertices for the named algorithm.
// Supported names: "uf", "hlt", "expander".
std::unique_ptr<DynamicConnectivity> make_algorithm(const std::string& name,
                                                    Vertex n);

}  // namespace dyncon
