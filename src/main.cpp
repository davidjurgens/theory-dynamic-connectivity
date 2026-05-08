// dyncon: dynamic-connectivity benchmark driver.
//
// Usage:
//   dyncon --algo {uf,hlt,expander} --workload <path>
//          [--phi <float>] [--alpha <float>] [--levels <int>]
//          [--out <csv>]   [--summary <csv>]
//          [--validate <truth>]
//
// Stdout receives a single human-readable summary line.
// --out, if given, receives per-operation timing rows.
// --summary, if given, appends one row to a global summary CSV.
// --validate cross-checks query answers against a ground-truth file.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "dynamic_connectivity.h"
#include "stats.h"
#include "timer.h"
#include "workload.h"

namespace {

struct CliArgs {
    std::string algo = "expander";
    std::string workload;
    std::string out_path;
    std::string summary_path;
    std::string validate_path;
    std::map<std::string, double> params;
};

[[noreturn]] void die(const std::string& msg) {
    std::cerr << "error: " << msg << "\n";
    std::exit(2);
}

CliArgs parse(int argc, char** argv) {
    CliArgs a;
    for (int i = 1; i < argc; ++i) {
        const std::string s = argv[i];
        auto need = [&](const char* what) -> std::string {
            if (i + 1 >= argc) die(std::string("missing value for ") + what);
            return std::string(argv[++i]);
        };
        if (s == "--algo") a.algo = need("--algo");
        else if (s == "--workload") a.workload = need("--workload");
        else if (s == "--out") a.out_path = need("--out");
        else if (s == "--summary") a.summary_path = need("--summary");
        else if (s == "--validate") a.validate_path = need("--validate");
        else if (s == "--phi") a.params["phi"] = std::stod(need("--phi"));
        else if (s == "--alpha") a.params["alpha"] = std::stod(need("--alpha"));
        else if (s == "--levels") a.params["levels"] = std::stod(need("--levels"));
        else if (s == "-h" || s == "--help") {
            std::cout << "see header of main.cpp for usage\n";
            std::exit(0);
        } else {
            die("unknown flag: " + s);
        }
    }
    if (a.workload.empty()) die("--workload is required");
    return a;
}

std::map<std::int64_t, int> load_truth(const std::string& path) {
    std::map<std::int64_t, int> t;
    std::ifstream in(path);
    if (!in) die("could not open truth: " + path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::int64_t idx;
        int val;
        if (sscanf(line.c_str(), "%lld %d", static_cast<long long*>(
                       reinterpret_cast<long long*>(&idx)), &val) == 2) {
            t[idx] = val;
        }
    }
    return t;
}

}  // namespace

int main(int argc, char** argv) {
    using namespace dyncon;
    const CliArgs args = parse(argc, argv);

    Workload wl = load_workload(args.workload);
    auto algo = make_algorithm(args.algo, wl.header.n);
    for (const auto& kv : args.params) algo->set_param(kv.first, kv.second);

    std::map<std::int64_t, int> truth;
    if (!args.validate_path.empty()) truth = load_truth(args.validate_path);

    std::ofstream per_op;
    if (!args.out_path.empty()) {
        per_op.open(args.out_path);
        per_op << "op_index,op_kind,latency_ns\n";
    }

    Histogram h_insert, h_delete, h_query;
    std::int64_t mismatches = 0;

    Stopwatch sw;
    for (const auto& op : wl.ops) {
        sw.start();
        switch (op.kind) {
            case OpKind::Insert: algo->insert(op.u, op.v); break;
            case OpKind::Delete: algo->erase(op.u, op.v); break;
            case OpKind::Query: {
                bool got = algo->connected(op.u, op.v);
                auto it = truth.find(op.index);
                if (it != truth.end() && it->second != (got ? 1 : 0)) {
                    ++mismatches;
                }
                break;
            }
        }
        const std::int64_t ns = sw.stop_ns();
        switch (op.kind) {
            case OpKind::Insert: h_insert.observe(ns); break;
            case OpKind::Delete: h_delete.observe(ns); break;
            case OpKind::Query:  h_query.observe(ns);  break;
        }
        if (per_op.is_open()) {
            const char* k = op.kind == OpKind::Insert ? "INSERT"
                          : op.kind == OpKind::Delete ? "DELETE" : "QUERY";
            per_op << op.index << "," << k << "," << ns << "\n";
        }
    }

    auto print_hist = [](const std::string& name, Histogram& h) {
        std::cout << "  " << name << ": n=" << h.count()
                  << " mean=" << h.mean()
                  << " p50=" << h.percentile(0.50)
                  << " p99=" << h.percentile(0.99)
                  << " max=" << h.max() << " ns\n";
    };
    std::cout << "algorithm=" << algo->name() << " workload=" << args.workload
              << " n=" << wl.header.n << " m=" << wl.header.m
              << " ops=" << wl.ops.size() << "\n";
    print_hist("insert", h_insert);
    print_hist("delete", h_delete);
    print_hist("query",  h_query);
    if (!truth.empty()) {
        std::cout << "  validation: " << mismatches << " mismatch(es) over "
                  << truth.size() << " checked queries\n";
    }

    if (!args.summary_path.empty()) {
        // append a row to the global summary CSV; create header if file is empty
        std::ifstream check(args.summary_path);
        const bool empty = !check || check.peek() == std::ifstream::traits_type::eof();
        check.close();
        std::ofstream sum(args.summary_path, std::ios::app);
        if (empty) {
            sum << "algorithm,workload,n,m,ops,"
                   "insert_mean_ns,insert_p99_ns,"
                   "delete_mean_ns,delete_p99_ns,"
                   "query_mean_ns,query_p99_ns,"
                   "phi,alpha,levels,validation_mismatches\n";
        }
        auto get = [&](const std::string& k, double def) {
            auto it = args.params.find(k);
            return it == args.params.end() ? def : it->second;
        };
        sum << algo->name() << "," << args.workload << "," << wl.header.n
            << "," << wl.header.m << "," << wl.ops.size() << ","
            << h_insert.mean() << "," << h_insert.percentile(0.99) << ","
            << h_delete.mean() << "," << h_delete.percentile(0.99) << ","
            << h_query.mean() << ","  << h_query.percentile(0.99) << ","
            << get("phi", -1) << "," << get("alpha", -1) << ","
            << get("levels", -1) << "," << mismatches << "\n";
    }

    return mismatches > 0 ? 1 : 0;
}
