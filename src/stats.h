#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace dyncon {

class Histogram {
   public:
    void observe(std::int64_t v) { samples_.push_back(v); }

    std::size_t count() const { return samples_.size(); }

    double mean() const {
        if (samples_.empty()) return 0.0;
        long double s = 0.0L;
        for (auto v : samples_) s += static_cast<long double>(v);
        return static_cast<double>(s / samples_.size());
    }

    double stdev() const {
        if (samples_.size() < 2) return 0.0;
        const double mu = mean();
        long double s = 0.0L;
        for (auto v : samples_) {
            const long double d = static_cast<long double>(v) - mu;
            s += d * d;
        }
        return static_cast<double>(std::sqrt(s / (samples_.size() - 1)));
    }

    double percentile(double p) {
        if (samples_.empty()) return 0.0;
        std::vector<std::int64_t> sorted(samples_);
        std::sort(sorted.begin(), sorted.end());
        const double idx = p * (sorted.size() - 1);
        const std::size_t lo = static_cast<std::size_t>(std::floor(idx));
        const std::size_t hi = static_cast<std::size_t>(std::ceil(idx));
        if (lo == hi) return static_cast<double>(sorted[lo]);
        const double w = idx - lo;
        return sorted[lo] * (1.0 - w) + sorted[hi] * w;
    }

    std::int64_t max() const {
        if (samples_.empty()) return 0;
        return *std::max_element(samples_.begin(), samples_.end());
    }

   private:
    std::vector<std::int64_t> samples_;
};

}  // namespace dyncon
