#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H

#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <numeric>
#include <cmath>
#include "search.h"
#include "utils.h"

using std::vector;
using std::string;

namespace common_utils {

// Calculate average recall from a vector of recall values
inline float compute_avg_recall(const vector<float>& recalls) {
    if (recalls.empty()) return 0.0f;
    float sum = std::accumulate(recalls.begin(), recalls.end(), 0.0f);
    return sum / recalls.size();
}

// Calculate average approximation factor from a vector of AF values
inline float compute_avg_af(const vector<float>& afs) {
    if (afs.empty()) return 1.0f;
    float sum = std::accumulate(afs.begin(), afs.end(), 0.0f);
    return sum / afs.size();
}

// Calculate average query time in milliseconds
inline double compute_avg_query_time_ms(double total_query_time, int num_queries) {
    if (num_queries == 0) return 0.0;
    return (total_query_time / num_queries) * 1000.0; // Convert seconds to milliseconds
}

// Calculate queries per second (QPS)
inline float compute_qps(int num_queries, double total_query_time) {
    if (total_query_time == 0.0) return 0.0f;
    return static_cast<float>(num_queries) / total_query_time;
}

// Print a separator line
inline void print_separator(int width, char ch) {
    std::cout << string(width, ch) << std::endl;
}

// Validate that required file paths are provided
inline bool validate_required_files(const string& train_file, const string& test_file, const string& output_file) {
    return !train_file.empty() && !test_file.empty() && !output_file.empty();
}

// Validate dataset type is either mnist or sift
inline bool validate_dataset_type(const string& type) {
    return type == "mnist" || type == "sift";
}

// Extract point indices from vector of point_distance structs
inline vector<int> extract_point_indices(const vector<search::point_distance>& results) {
    vector<int> indices;
    indices.reserve(results.size());
    for (const auto& pd : results) {
        indices.push_back(pd.point);
    }
    return indices;
}

// Compute true k-nearest neighbors using brute force
template<typename T>
vector<int> compute_true_knn(const vector<T>& query, const vector<vector<T>>& dataset, int N) {
    struct IndexDist {
        int index;
        double dist;
        bool operator<(const IndexDist& other) const {
            return dist < other.dist;
        }
    };

    vector<IndexDist> distances;
    distances.reserve(dataset.size());

    for (size_t i = 0; i < dataset.size(); ++i) {
        double dist = get_distance(query, dataset[i]);
        distances.push_back({static_cast<int>(i), dist});
    }

    // Partial sort to get only N nearest neighbors
    int limit = std::min(N, static_cast<int>(distances.size()));
    std::partial_sort(distances.begin(),
                     distances.begin() + limit,
                     distances.end());

    vector<int> result;
    result.reserve(limit);
    for (int i = 0; i < limit; ++i) {
        result.push_back(distances[i].index);
    }

    return result;
}

// Wrapper functions for compatibility with existing utils.h functions
inline float compute_recall(const vector<int>& approximate, const vector<int>& true_neighbors) {
    return ::compute_recall(approximate, true_neighbors);
}

inline float compute_approximation_factor(double approx_dist, double true_dist) {
    return ::compute_approximation_factor(approx_dist, true_dist);
}

template<typename T>
double get_distance(const vector<T>& query, const vector<T>& point) {
    return ::get_distance(query, point);
}

} // namespace common_utils

#endif // COMMON_UTILS_H
