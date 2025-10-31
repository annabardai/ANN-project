#ifndef LSH_UTILS_H
#define LSH_UTILS_H

#include <vector>
#include <random>

namespace lsh_utils {

//compute a single LSH hash value h(p) for a given point
int compute_lsh_hash(const std::vector<double>& point,
                     const std::vector<double>& v,
                     double t,
                     double w);

//template overload for different data types
template<typename T>
int compute_lsh_hash(const std::vector<T>& point,
                     const std::vector<double>& v,
                     double t,
                     double w);

//generates random Gaussian vectors for LSH hash functions
std::vector<std::vector<double>> generate_random_gaussian_vectors(
    int num_vectors,
    int dimensions,
    std::mt19937& generator);

//generates random uniform offsets for LSH hash functions
std::vector<double> generate_random_uniform_offsets(
    int num_values,
    double w,
    std::mt19937& generator);

} // namespace lsh_utils

// Include template implementation
#include "lsh_utils.tpp"

#endif // LSH_UTILS_H
