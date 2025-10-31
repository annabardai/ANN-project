#ifndef IVFPQ_TEMPLATE_TPP
#define IVFPQ_TEMPLATE_TPP

#include <algorithm>
#include <cmath>
#include <limits>
#include "distance.h"
#include "utils.h"

namespace ivfpq {

// Constructor
template<typename T>
IVFPQ<T>::IVFPQ(const std::vector<std::vector<T>>& all_points,
                int n1, int kclusters1, int nprobe1, int M1, int nbits1, int r1, int seed) {
    
    number_of_points = all_points.size();
    dimensions = all_points[0].size();
    all_p = all_points;
    
    n = n1;
    kclusters = kclusters1;
    nprobe = nprobe1;
    M = M1;
    nbits = nbits1;
    r = r1;
    
    subvector_dim = dimensions / M;
    
    subvector_dim = dimensions / M;
    
    // Convert data to double
    std::vector<std::vector<double>> data_double;
    data_double.reserve(number_of_points);
    for (const auto& point : all_p) {
        data_double.emplace_back(point.begin(), point.end());
    }
    
    // Step 1: Coarse clustering
    centroids = kmeans::kmeans_lloyd(data_double, kclusters, seed);
    inverted_lists.resize(kclusters);
    
    for (int i = 0; i < number_of_points; ++i) {
        int cluster = find_nearest_centroid(all_p[i]);
        inverted_lists[cluster].push_back(i);
    }
    
    // Step 2: Compute residuals
    std::vector<std::vector<double>> residuals(number_of_points);
    for (int i = 0; i < number_of_points; ++i) {
        std::vector<double> point_double(all_p[i].begin(), all_p[i].end());
        int cluster = find_nearest_centroid(all_p[i]);
        residuals[i] = compute_res(point_double, centroids[cluster]);
    }
    
    // Step 3: Product Quantization
    int num_subcentroids = (1 << nbits);
    pq_codebooks.resize(M);
    pq_codes.resize(number_of_points);
    
    for (int m = 0; m < M; ++m) {
        // Extract m-th subvector from all residuals
        std::vector<std::vector<double>> subvectors;
        subvectors.reserve(number_of_points);
        for (int i = 0; i < number_of_points; ++i) {
            std::vector<double> subvec;
            int start = m * subvector_dim;
            int end = std::min(start + subvector_dim, dimensions);
            for (int d = start; d < end; ++d) {
                subvec.push_back(residuals[i][d]);
            }
            subvectors.push_back(subvec);
        }
        
        // Run k-means on subvectors
        pq_codebooks[m] = kmeans::kmeans_lloyd(subvectors, num_subcentroids, seed + m);
    }
    
    // Step 4: Encode all residuals
    for (int i = 0; i < number_of_points; ++i) {
        pq_codes[i] = encode_res(residuals[i]);
    }
}

// Find nearest centroid
template<typename T>
int IVFPQ<T>::find_nearest_centroid(const std::vector<T>& point) {
    // Use centralized helper function to avoid code duplication
    return ::find_nearest_centroid(point, centroids);
}

// Find nprobe nearest centroids
template<typename T>
std::vector<int> IVFPQ<T>::find_nearest_centroids(const std::vector<T>& point, int num_centroids) {
    // Use centralized helper function to avoid code duplication
    return ::find_nearest_centroids(point, centroids, num_centroids);
}

// Compute residual
template<typename T>
std::vector<double> IVFPQ<T>::compute_res(const std::vector<double>& point, 
                                                const std::vector<double>& centroid) {
    std::vector<double> residual(point.size());
    for (size_t i = 0; i < point.size(); ++i) {
        residual[i] = point[i] - centroid[i];
    }
    return residual;
}

// Encode residual using PQ
template<typename T>
std::vector<int> IVFPQ<T>::encode_res(const std::vector<double>& residual) {
    std::vector<int> codes(M);
    
    for (int m = 0; m < M; ++m) {
        int start = m * subvector_dim;
        int end = std::min(start + subvector_dim, dimensions);
        
        // Extract m-th subvector
        std::vector<double> subvector;
        for (int d = start; d < end; ++d) {
            subvector.push_back(residual[d]);
        }
        
        // Find nearest sub-centroid
        int nearest_code = 0;
        double min_dist = std::numeric_limits<double>::max();
        for (size_t s = 0; s < pq_codebooks[m].size(); ++s) {
            double dist = distance::distance(subvector, pq_codebooks[m][s], 2);
            if (dist < min_dist) {
                min_dist = dist;
                nearest_code = s;
            }
        }
        codes[m] = nearest_code;
    }
    return codes;
}

// Asymmetric Distance Computation
template<typename T>
double IVFPQ<T>::compute_asymmetric_distance(const std::vector<double>& query_res, 
                                              const std::vector<int>& pq_code) {
    double distance = 0.0;
    
    for (int m = 0; m < M; ++m) {
        int start = m * subvector_dim;
        int end = std::min(start + subvector_dim, dimensions);
        
        // Extract m-th subvector from query residual
        std::vector<double> query_subvector;
        for (int d = start; d < end; ++d) {
            query_subvector.push_back(query_res[d]);
        }
        
        // Get sub-centroid for this code
        int code = pq_code[m];
        const std::vector<double>& sub_centroid = pq_codebooks[m][code];

        // Add squared distance in this subspace
        double sub_dist = distance::distance(query_subvector, sub_centroid, 2);
        distance += sub_dist * sub_dist;
    }
    
    return std::sqrt(distance);
}

// k-NN search
template<typename T>
std::vector<search::point_distance> IVFPQ<T>::n_nearest_neighbors(const std::vector<T>& q) {
    std::vector<double> q_double(q.begin(), q.end());
    std::vector<int> probe_clusters = find_nearest_centroids(q, nprobe);
    
    std::vector<search::point_distance> candidates;
    
    for (int cluster_id : probe_clusters) {
        std::vector<double> query_res = compute_res(q_double, centroids[cluster_id]);
        
        for (int point_idx : inverted_lists[cluster_id]) {
            double dist = compute_asymmetric_distance(query_res, pq_codes[point_idx]);
            candidates.push_back({point_idx, dist});
        }
    }

    if (candidates.empty()) {
        return std::vector<search::point_distance>();
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const search::point_distance& a, const search::point_distance& b) {
                  return a.dist < b.dist;
              });
    
    int return_size = std::min(n, static_cast<int>(candidates.size()));
    return std::vector<search::point_distance>(candidates.begin(), candidates.begin() + return_size);
}

// Range search
template<typename T>
std::vector<search::point_distance> IVFPQ<T>::range_search(const std::vector<T>& q, int r_param) {
    if (r_param > 0) {
        r = r_param;
    }
    
    std::vector<double> q_double(q.begin(), q.end());
    std::vector<int> probe_clusters = find_nearest_centroids(q, nprobe);
    
    std::vector<search::point_distance> results;
    
    for (int cluster_id : probe_clusters) {
        std::vector<double> query_res = compute_res(q_double, centroids[cluster_id]);
        
        for (int point_idx : inverted_lists[cluster_id]) {
            double dist = compute_asymmetric_distance(query_res, pq_codes[point_idx]);
            if (dist <= r) {
                results.push_back({point_idx, dist});
            }
        }
    }

    std::sort(results.begin(), results.end(),
              [](const search::point_distance& a, const search::point_distance& b) {
                  return a.dist < b.dist;
              });
    return results;
}

} // namespace ivfpq

#endif // IVFPQ_TEMPLATE_TPP
