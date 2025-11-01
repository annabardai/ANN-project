#ifndef LSH_UTILS_TPP
#define LSH_UTILS_TPP

#include <cmath>
#include <numeric>

namespace lsh_utils {

// Template version for different point types
template<typename T>
int compute_lsh_hash(const std::vector<T>& point,
                     const std::vector<double>& v,
                     double t,
                     double w) {
    // Compute dot product v·p
    double dot_product = 0.0;
    for (size_t i = 0; i < point.size(); ++i) {
        dot_product += static_cast<double>(point[i]) * v[i];
    }

    // Return floor((v·p + t) / w)
    return static_cast<int>(std::floor((dot_product + t) / w));
}

} // namespace lsh_utils

#endif // LSH_UTILS_TPP
