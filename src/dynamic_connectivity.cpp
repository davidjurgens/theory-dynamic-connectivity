#include "dynamic_connectivity.h"

#include <stdexcept>

#include "expander.h"
#include "hlt.h"
#include "uf_algorithm.h"

namespace dyncon {

std::unique_ptr<DynamicConnectivity> make_algorithm(const std::string& name,
                                                    Vertex n) {
    if (name == "uf") return std::make_unique<UfAlgorithm>(n);
    if (name == "hlt") return std::make_unique<HltAlgorithm>(n);
    if (name == "expander") return std::make_unique<ExpanderAlgorithm>(n);
    throw std::runtime_error("unknown algorithm: " + name);
}

}  // namespace dyncon
