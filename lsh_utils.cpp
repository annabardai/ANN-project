#include "lsh_utils.h"
#include <cmath>
#include <numeric>

namespace lsh_utils {

int compute_lsh_hash(const std::vector<double>& point,
                     const std::vector<double>& v,
                     double t,
                     double w) {
    // Compute dot product v·p
    double dot_product = std::inner_product(point.begin(), point.end(),
                                           v.begin(), 0.0);

    // Return floor((v·p + t) / w)
    return static_cast<int>(std::floor((dot_product + t) / w));
}

std::vector<std::vector<double>> generate_random_gaussian_vectors(
    int num_vectors,
    int dimensions,
    std::mt19937& generator) {

    std::normal_distribution<double> distribution(0.0, 1.0);
    std::vector<std::vector<double>> vectors(num_vectors, std::vector<double>(dimensions));

    for (int i = 0; i < num_vectors; ++i) {
        for (int d = 0; d < dimensions; ++d) {
            vectors[i][d] = distribution(generator);
        }
    }

    return vectors;
}

std::vector<double> generate_random_uniform_offsets(
    int num_values,
    double w,
    std::mt19937& generator) {

    std::uniform_real_distribution<double> distribution(0.0, w);
    std::vector<double> offsets(num_values);

    for (int i = 0; i < num_values; ++i) {
        offsets[i] = distribution(generator);
    }

    return offsets;
}

} // namespace lsh_utils
