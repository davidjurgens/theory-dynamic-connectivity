#pragma once

#include <chrono>
#include <cstdint>

namespace dyncon {

class Stopwatch {
   public:
    void start() { t0_ = clock::now(); }
    std::int64_t stop_ns() {
        const auto t1 = clock::now();
        return std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0_)
            .count();
    }

   private:
    using clock = std::chrono::steady_clock;
    clock::time_point t0_{};
};

}  // namespace dyncon
