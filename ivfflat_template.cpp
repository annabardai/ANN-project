#ifndef IVFFLAT_TEMPLATE_TPP
#define IVFFLAT_TEMPLATE_TPP

#include <algorithm>
#include <cmath>
#include <limits>
#include "distance.h"
#include "utils.h"

namespace ivfflat {

// constructor: builds the IVFFlat index
template<typename T>
IVFFlat<T>::IVFFlat(const std::vector<std::vector<T>>& all_points,
                    int n1, int kclusters1, int nprobe1, int r1, int seed) {
    
<<<<<<< HEAD
    number_of_points = all_points.size();
=======
    how_many = all_points.size();
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    dimensions = all_points[0].size();
    all_p = all_points;
    
    // Set parameters
    n = n1;
    kclusters = kclusters1;
    nprobe = nprobe1;
    r = r1;
    
    // Convert data to double for k-means (k-means works with double)
    std::vector<std::vector<double>> data_double;
<<<<<<< HEAD
    data_double.reserve(number_of_points);
=======
    data_double.reserve(how_many);
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    for (const auto& point : all_p) {
        data_double.emplace_back(point.begin(), point.end());
    }
    
    // Run k-means clustering using Lloyd's algorithm
    centroids = kmeans::kmeans_lloyd(data_double, kclusters, seed);
    
    // Initialize inverted lists
    inverted_lists.resize(kclusters);
    
    // Assign each point to its nearest centroid
<<<<<<< HEAD
    for (int i = 0; i < number_of_points; ++i) {
=======
    for (int i = 0; i < how_many; ++i) {
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        int nearest_cluster = find_nearest_centroid(all_p[i]);
        inverted_lists[nearest_cluster].push_back(i);
    }
}

// find nearest centroid to a point
template<typename T>
int IVFFlat<T>::find_nearest_centroid(const std::vector<T>& point) {
    // Use centralized helper function to avoid code duplication
    return ::find_nearest_centroid(point, centroids);
}

// find nprobe nearest centroids to a point
template<typename T>
std::vector<int> IVFFlat<T>::find_nearest_centroids(const std::vector<T>& point, int num_centroids) {
    // helper func
    return ::find_nearest_centroids(point, centroids, num_centroids);
}

// knn search
template<typename T>
std::vector<search::point_distance> IVFFlat<T>::n_nearest_neighbors(const std::vector<T>& q) {
    // Find nprobe nearest centroids to query
    std::vector<int> probe_clusters = find_nearest_centroids(q, nprobe);
    
    // Collect candidates from the nprobe nearest clusters
    std::vector<int> candidates;
    for (int cluster_id : probe_clusters) {
        // Add all points from this cluster
        for (int point_idx : inverted_lists[cluster_id]) {
            candidates.push_back(point_idx);
        }
    }
    
    // No candidates found
    if (candidates.empty()) {
        return std::vector<search::point_distance>();
    }
    
    // Build candidate points vector - convert to double for search functions
    std::vector<std::vector<double>> candidate_points;
    candidate_points.reserve(candidates.size());
    for (int idx : candidates) {
        candidate_points.emplace_back(all_p[idx].begin(), all_p[idx].end());
    }
    
    // Convert query to double for search functions
    std::vector<double> q_double(q.begin(), q.end());
    
    // Use search::nearest_neighbors with L2 norm (p=2)
    std::vector<search::point_distance> results =
        search::nearest_neighbors(candidate_points, q_double, n, 2);
    
    // Map back to original indices in the full dataset
    for (size_t i = 0; i < results.size(); ++i) {
        results[i].point = candidates[results[i].point];
    }
    
    return results;
}

// range search
template<typename T>
std::vector<search::point_distance> IVFFlat<T>::range_search(const std::vector<T>& q, int r_param) {
    // Update radius if specified
    if (r_param > 0) {
        r = r_param;
    }
    
    // Find nprobe nearest centroids to query
    std::vector<int> probe_clusters = find_nearest_centroids(q, nprobe);
    
    // Collect candidates from the nprobe nearest clusters
    std::vector<int> candidates;
    for (int cluster_id : probe_clusters) {
        // Add all points from this cluster
        for (int point_idx : inverted_lists[cluster_id]) {
            candidates.push_back(point_idx);
        }
    }
    
    // No candidates found
    if (candidates.empty()) {
        return std::vector<search::point_distance>();
    }
    
    // Build candidate points vector - convert to double for search functions
    std::vector<std::vector<double>> candidate_points;
    candidate_points.reserve(candidates.size());
    for (int idx : candidates) {
        candidate_points.emplace_back(all_p[idx].begin(), all_p[idx].end());
    }
    
    // Convert query to double for search functions
    std::vector<double> q_double(q.begin(), q.end());
    
    // Use range search with L2 norm (p=2)
    std::vector<search::point_distance> results =
        search::range_search(candidate_points, q_double, static_cast<double>(r), 2);
    
    // Map back to original indices in the full dataset
    for (size_t i = 0; i < results.size(); ++i) {
        results[i].point = candidates[results[i].point];
    }
    
    return results;
}

// get cluster added
template<typename T>
std::vector<int> IVFFlat<T>::get_cluster_added() const {
<<<<<<< HEAD
    std::vector<int> added(number_of_points);

    for (int i = 0; i < number_of_points; ++i) {
=======
    std::vector<int> added(how_many);

    for (int i = 0; i < how_many; ++i) {
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
        // Find which cluster contains this point
        for (int cluster_id = 0; cluster_id < kclusters; ++cluster_id) {
            for (int point_idx : inverted_lists[cluster_id]) {
                if (point_idx == i) {
                    added[i] = cluster_id;
                    goto next_point;
                }
            }
        }
        next_point:;
    }

    return added;
}

} // namespace ivfflat

#endif
