#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "graph_types.h"

namespace dyncon {

struct WorkloadHeader {
    std::int32_t n = 0;
    std::int32_t m = 0;
    std::int64_t ops = 0;
    std::int64_t seed = 0;
    std::string model;
};

struct Workload {
    WorkloadHeader header;
    std::vector<Operation> ops;
};

Workload load_workload(const std::string& path);

}  // namespace dyncon
