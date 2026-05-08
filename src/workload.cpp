#include "workload.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace dyncon {

namespace {

void parse_header_kv(const std::string& token, WorkloadHeader& h) {
    const auto eq = token.find('=');
    if (eq == std::string::npos) return;
    const std::string k = token.substr(0, eq);
    const std::string v = token.substr(eq + 1);
    if (k == "n") h.n = std::atoi(v.c_str());
    else if (k == "m") h.m = std::atoi(v.c_str());
    else if (k == "ops") h.ops = std::atoll(v.c_str());
    else if (k == "seed") h.seed = std::atoll(v.c_str());
    else if (k == "model") h.model = v;
}

}  // namespace

Workload load_workload(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("could not open workload: " + path);
    Workload wl;
    std::string line;
    std::int64_t op_index = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line[0] == '#') {
            // header line: "# n=... m=... ops=... seed=... model=..."
            std::istringstream iss(line.substr(1));
            std::string tok;
            while (iss >> tok) parse_header_kv(tok, wl.header);
            continue;
        }
        std::istringstream iss(line);
        std::string op;
        Vertex u, v;
        if (!(iss >> op >> u >> v)) continue;
        Operation o;
        o.u = u;
        o.v = v;
        o.index = op_index++;
        if (op == "INSERT") o.kind = OpKind::Insert;
        else if (op == "DELETE") o.kind = OpKind::Delete;
        else if (op == "QUERY")  o.kind = OpKind::Query;
        else throw std::runtime_error("bad op token: " + op);
        wl.ops.push_back(o);
    }
    if (wl.header.n <= 0) {
        // infer n from data if header was missing
        Vertex maxv = 0;
        for (const auto& o : wl.ops) maxv = std::max({maxv, o.u, o.v});
        wl.header.n = maxv + 1;
    }
    return wl;
}

}  // namespace dyncon
