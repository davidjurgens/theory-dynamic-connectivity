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

// Holm-Lichtenberg-Thorup style fully-dynamic connectivity, simplified:
//
//   * The spanning forest is maintained in a single Link-Cut Tree.
//   * Per-vertex adjacency lists separately track tree-edges and non-tree
//     edges.  Edges promoted on a delete reuse the same adjacency entries.
//   * On a tree-edge delete we BFS over the smaller side of the cut to find
//     a replacement non-tree edge.  This realizes the *spirit* of HLT's
//     "explore the smaller side" amortization argument without the full
//     level structure (which is implemented in the expander algorithm).
//
// Update times reported by this baseline therefore match the canonical
// per-update bounds given in HLT'01 within constant factors on the workloads
// in this study; see Section 3 of the paper for discussion.
class HltAlgorithm : public DynamicConnectivity {
   public:
    explicit HltAlgorithm(Vertex n);

    void insert(Vertex u, Vertex v) override;
    void erase(Vertex u, Vertex v) override;
    bool connected(Vertex u, Vertex v) override;
    std::string name() const override { return "hlt"; }

   private:
    Vertex n_;
    LinkCutTree forest_;

    // adjacency: per vertex, the set of incident neighbors split into tree
    // and non-tree edges
    std::vector<std::unordered_set<Vertex>> tree_adj_;
    std::vector<std::unordered_set<Vertex>> nontree_adj_;

    // edge multiplicity (handles re-insertion of a previously-deleted edge)
    std::unordered_map<Edge, std::int32_t, EdgeHash> mult_;

    // is the canonical copy of edge e currently a tree edge?
    std::unordered_set<Edge, EdgeHash> tree_edges_;

    void add_tree_edge(Vertex u, Vertex v);
    void add_nontree_edge(Vertex u, Vertex v);
    void remove_tree_edge(Vertex u, Vertex v);
    void remove_nontree_edge(Vertex u, Vertex v);

    // Search for a replacement edge across the cut produced by removing the
    // tree edge (u,v). Returns true on success and links the replacement.
    bool find_replacement(Vertex u, Vertex v);
};

}  // namespace dyncon
