#ifndef IVFFLAT_H
#define IVFFLAT_H

#include <vector>
#include "search.h"
#include "kmeans.h"

namespace ivfflat {

// IVFFlat index: partitions data with k-means and searches within nearest clusters
template<typename T>
class IVFFlat {
private:
    // Dataset
    std::vector<std::vector<T>> all_p;   // All dataset points
<<<<<<< HEAD
    int number_of_points;                        // Number of points
=======
    int how_many;                        // Number of points
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
    int dimensions;                      // Dimensionality

    // Parameters
    int n;                               // Number of nearest neighbors
    int kclusters;                       // Number of clusters
    int nprobe;                          // Number of clusters to probe
    int r;                               // Radius for range search

    // Index structure
    std::vector<std::vector<double>> centroids;     // Cluster centroids
    std::vector<std::vector<int>> inverted_lists;   // Cluster → point indices

    // Helper functions
    int find_nearest_centroid(const std::vector<T>& point);
    std::vector<int> find_nearest_centroids(const std::vector<T>& point, int num_centroids);

public:
    // Constructor: builds the IVFFlat index
    IVFFlat(const std::vector<std::vector<T>>& all_points,
            int n1, int kclusters1, int nprobe1, int r1, int seed = 1);

    // k-NN search: find n nearest neighbors
    std::vector<search::point_distance> n_nearest_neighbors(const std::vector<T>& q);

    // Range search: find points within radius r
    std::vector<search::point_distance> range_search(const std::vector<T>& q, int r_param = -1);

    // Get cluster assignment for all points
    std::vector<int> get_cluster_added() const;

    // Get number of clusters
    int get_num_clusters() const { return kclusters; }

    // Get centroids
    const std::vector<std::vector<double>>& get_centroids() const { return centroids; }
};

} // namespace ivfflat

// Include template implementation
#include "ivfflat_template.cpp"

#endif // IVFFLAT_H
