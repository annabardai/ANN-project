#ifndef UTILS_H
#define UTILS_H

#include <vector>
#include <string>
#include <iostream>
#include <limits>
#include <algorithm>
#include "distance.h"

using std::vector;
using std::string;


struct Config {
    // File paths
    string input_file;           // training dataset file
    string query_file;           // query dataset file
    string output_file;          // output results file
    string type = "mnist";       // dataset type: "mnist" or "sift"

    // flags for choosing algorithm
    bool use_lsh = false;        // Use lsh
    bool use_hypercube = false;  // Use hypercube
    bool use_ivfflat = false;    // Use inverted file with flat quantization
    bool use_ivfpq = false;      // Use inverted file with product quantization
    bool range_enabled = true;   // Enable range search
    // Common parameters
    int seed = 1;                // rand seed
    int N = 1;                   // number of nearest neighbors to return
    float R = 2000;              // range search radius (default for MNIST)
    int max_queries = -1;        // max queries to process (-1 = all)
    int max_train = -1;
    // LSH parameters
    int k = 4;                   // number of hash functions per table
    int l = 5;                   // number of hash tables
    float w = 4.0;               // bucket width

    // hypercube parameters
    int kproj = 3;               // dimensionality of hypercube (k' in paper)
    int M = 10;                  // max candidates to check
    int probes = 2;              // number of vertices to probe

    // IVFFlat and IVFPQ parameters
    int kclusters = 50;          // number of coarse clusters
    int nprobe = 5;              // number of clusters to probe

    // IVFPQ-specific parameters
    int nbits = 8;               // bits per subquantizer (2^8 = 256 clusters)
};

// Utility functions
double round_decimals(double value, int decimals = 6);
float compute_approximation_factor(double approx_dist, double true_dist);
float compute_recall(const vector<int>& approximate, const vector<int>& true_neighbors);
Config parse_args(int argc, char* argv[]);

// Compute L2 distance between two vectors
template<typename T>
double get_distance(const vector<T>& query, const vector<T>& point) {
    vector<double> q_double(query.begin(), query.end());
    vector<double> p_double(point.begin(), point.end());
    return distance::distance(q_double, p_double, 2); // L2 distance
}

// Find the index of the nearest centroid to a given point
// Used by IVF-based algorithms for quantization
template<typename T>
int find_nearest_centroid(const vector<T>& point, const vector<vector<double>>& centroids) {
    int nearest = 0;
    double min_dist = std::numeric_limits<double>::max();

    // Convert point to double for distance computation
    vector<double> point_double(point.begin(), point.end());

    for (size_t i = 0; i < centroids.size(); ++i) {
        double dist = distance::distance(point_double, centroids[i], 2);
        if (dist < min_dist) {
            min_dist = dist;
            nearest = i;
        }
    }

    return nearest;
}

// Find the indices of the nprobe nearest centroids to a given p
template<typename T>
vector<int> find_nearest_centroids(const vector<T>& point,
                                   const vector<vector<double>>& centroids,
                                   int num_centroids) {
    // Convert point to double
    vector<double> point_double(point.begin(), point.end());

    struct point_dist {
        int point;
        double dist;
    };

    // Compute distances to all centroids (simpler: vector of <dist,idx> pairs)
    vector<std::pair<double,int>> centroid_distances;
    centroid_distances.reserve(centroids.size());

    for (size_t i = 0; i < centroids.size(); ++i) {
        double dist = distance::distance(point_double, centroids[i], 2);
        centroid_distances.emplace_back(dist, static_cast<int>(i));
    }

    // Default sort orders pairs by .first then .second -> sorts by distance
    std::sort(centroid_distances.begin(), centroid_distances.end());

    // Return indices of nearest centroids
    vector<int> nearest_indices;
    int limit = std::min(num_centroids, static_cast<int>(centroid_distances.size()));
    for (int i = 0; i < limit; ++i) {
        nearest_indices.push_back(centroid_distances[i].second);
    }
    return nearest_indices;
}

template<typename T>
void write_results(const string& filename, const Config& config,
                  const vector<vector<T>>& queries,
                  const vector<vector<T>>& dataset,
                  const vector<vector<int>>& approx_results,
                  const vector<vector<int>>& true_results,
                  const vector<vector<int>>& range_results,
                  const vector<float>& afs,
                  const vector<float>& recalls,
                  float qps,
                  double t_approx_avg,
                  double t_true_avg);

#endif // UTILS_H
