#ifndef KMEANS_H
#define KMEANS_H

#include <vector>
#include <random>
#include <cmath>
#include <limits>
#include <algorithm>
#include <iostream>
#include "distance.h"

namespace kmeans {

// Add each point to nearest centroid
// Returns vector of cluster added (one per data point)
inline std::vector<int> add_to_clusters(const std::vector<std::vector<double>>& data,
                                          const std::vector<std::vector<double>>& centroids) {
    std::vector<int> added(data.size());

    // For each data point, find its nearest centroid
    for (size_t i = 0; i < data.size(); ++i) {
        int nearest = 0;
        double min_dist = std::numeric_limits<double>::max();

        // Check distance to each centroid
        for (size_t j = 0; j < centroids.size(); ++j) {
            double dist = distance::euclidean_distance(data[i], centroids[j]);
            if (dist < min_dist) {
                min_dist = dist;
                nearest = j;
            }
        }

        added[i] = nearest;
    }

    return added;
}

// Update centroids based on current added
// Computes mean of all points added to each cluster
inline std::vector<std::vector<double>> update_centroids(
    const std::vector<std::vector<double>>& data,
    const std::vector<int>& added,
    int k) {

    int dimensions = data[0].size();
    std::vector<std::vector<double>> new_centroids(k, std::vector<double>(dimensions, 0.0));
    std::vector<int> counts(k, 0);

    // Sum up points in each cluster
    for (size_t i = 0; i < data.size(); ++i) {
        int cluster = added[i];
        counts[cluster]++;
        for (int d = 0; d < dimensions; ++d) {
            new_centroids[cluster][d] += data[i][d];
        }
    }

    // Average to get new centroids
    for (int j = 0; j < k; ++j) {
        if (counts[j] > 0) {
            // Compute mean by dividing sum by count
            for (int d = 0; d < dimensions; ++d) {
                new_centroids[j][d] /= counts[j];
            }
        } else {
            // Handle empty cluster: reinitialize with random point
            int random_idx = rand() % data.size();
            new_centroids[j] = data[random_idx];
        }
    }

    return new_centroids;
}

// Check if centroids have converged
// Returns true if all centroids moved less than threshold distance
inline bool has_converged(const std::vector<std::vector<double>>& old_centroids,
                         const std::vector<std::vector<double>>& new_centroids,
                         double threshold = 1e-4) {
    for (size_t i = 0; i < old_centroids.size(); ++i) {
        double dist = distance::euclidean_distance(old_centroids[i], new_centroids[i]);
        if (dist > threshold) {
            return false;
        }
    }
    return true;
}

// Lloyd's k-means algorithm with k-means++ initialization
// Returns k centroids computed from the input data
// Uses k-means++ for smart initialization based on slides
inline std::vector<std::vector<double>> kmeans_lloyd(
    const std::vector<std::vector<double>>& data,
    int k,
    int seed = 1,
    int max_iterations = 100) {

    if (data.empty()) {
        return std::vector<std::vector<double>>();
    }

    int n = data.size();
    int dimensions = data[0].size();

    // Ensure k is not larger than n
    k = std::min(k, n);

    // Initialize random number generator
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(0, n - 1);

    // Initialize centroids using k-means++ for better convergence
    std::vector<std::vector<double>> centroids;
    centroids.reserve(k);

    // Choose first centroid randomly
    centroids.push_back(data[dist(rng)]);

    // Choose remaining centroids using k-means++ initialization
    // Each new centroid is chosen with probability proportional to distance from existing centroids
    for (int i = 1; i < k; ++i) {
        std::vector<double> min_distances(n, std::numeric_limits<double>::max());

        // For each point, find distance to nearest existing centroid
        for (int j = 0; j < n; ++j) {
            for (const std::vector<double>& centroid : centroids) {
                double dist_val = distance::euclidean_distance(data[j], centroid);
                min_distances[j] = std::min(min_distances[j], dist_val);
            }
        }

        // Choose next centroid with probability proportional to squared distance
        double sum_squared_distances = 0.0;
        for (double d : min_distances) {
            sum_squared_distances += d * d;
        }

        std::uniform_real_distribution<double> uniform(0.0, sum_squared_distances);
        double target = uniform(rng);

        double total = 0.0;
        int next_centroid_idx = 0;
        for (int j = 0; j < n; ++j) {
            total += min_distances[j] * min_distances[j];
            if (total >= target) {
                next_centroid_idx = j;
                break;
            }
        }

        centroids.push_back(data[next_centroid_idx]);
    }

    std::vector<int> added;
    for (int iter = 0; iter < max_iterations; ++iter) {
        added = add_to_clusters(data, centroids);

        std::vector<std::vector<double>> new_centroids = update_centroids(data, added, k);

        // Check convergence
        if (has_converged(centroids, new_centroids)) {
            centroids = new_centroids;
            break;
        }

        centroids = new_centroids;
    }

    return centroids;
}

// Compute silhouette score for clustering evaluation
// Silhouette score measures how well points fit in their added clusters
// Score ranges from -1 to 1, higher is better
inline double compute_silhouette_score(const std::vector<std::vector<double>>& data,
                                const std::vector<int>& added,
                                int k) {
    int n = data.size();
    std::vector<double> silhouette_scores(n);

    // For each point, compute its silhouette score
    for (int i = 0; i < n; ++i) {
        int own_cluster = added[i];

        // Compute a(i): average distance to points in same cluster
        double a = 0.0;
        int count_same = 0;
        for (int j = 0; j < n; ++j) {
            if (i != j && added[j] == own_cluster) {
                a += distance::euclidean_distance(data[i], data[j]);
                count_same++;
            }
        }
        if (count_same > 0) {
            a /= count_same;
        }

        // Compute b(i): min average distance to points in other clusters
        double b = std::numeric_limits<double>::max();
        for (int c = 0; c < k; ++c) {
            if (c == own_cluster) continue;

            double avg_dist = 0.0;
            int count_other = 0;
            for (int j = 0; j < n; ++j) {
                if (added[j] == c) {
                    avg_dist += distance::euclidean_distance(data[i], data[j]);
                    count_other++;
                }
            }

            if (count_other > 0) {
                avg_dist /= count_other;
                b = std::min(b, avg_dist);
            }
        }

        // Compute silhouette for this point: (b - a) / max(a, b)
        if (count_same == 0) {
            silhouette_scores[i] = 0.0;
        } else {
            silhouette_scores[i] = (b - a) / std::max(a, b);
        }
    }

    // Return average silhouette score across all points
    double sum = 0.0;
    for (double s : silhouette_scores) {
        sum += s;
    }
    return sum / n;
}

// Find optimal k by maximizing silhouette score
// Tests different values of k and returns the one with highest silhouette score
inline int find_optimal_k(const std::vector<std::vector<double>>& data,
                         int k_min = 2,
                         int k_max = 100,
                         int seed = 1) {
    double best_silhouette = -1.0;
    int best_k = k_min;

    std::cout << "Finding optimal k using silhouette score..." << std::endl;

    // Try different values of k
    for (int k = k_min; k <= k_max; k += 5) {  
        // Run k-means clustering
        std::vector<std::vector<double>> centroids = kmeans_lloyd(data, k, seed);

        // Get cluster added
        std::vector<int> added = add_to_clusters(data, centroids);

        // Compute silhouette score for this k value
        double silhouette = compute_silhouette_score(data, added, k);

        std::cout << "k=" << k << ", silhouette=" << silhouette << std::endl;

        // Track best k so far
        if (silhouette > best_silhouette) {
            best_silhouette = silhouette;
            best_k = k;
        }
    }

    std::cout << "Optimal k: " << best_k << " (silhouette: " << best_silhouette << ")" << std::endl;

    return best_k;
}

} // namespace kmeans

<<<<<<< HEAD
#endif // KMEANS_H
=======
#endif // KMEANS_H
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
