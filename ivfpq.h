#ifndef IVFPQ_H
#define IVFPQ_H

// IVFPQ combines IVF with product quantization for memory-efficient search.
// - kclusters: number of  clusters
// - nprobe: number of clusters to probe during search
// - M: number of subvectors (more = finer quantization)
// - nbits: bits per subquant (2^nbits clusters per subvector)

#include <vector>
#include "search.h"
#include "kmeans.h"

namespace ivfpq {

template<typename T>
class IVFPQ {
private:
    // Data storage
    std::vector<std::vector<T>> all_p;
    int number_of_points;
    int dimensions;
    
    // Parameters
    int n;
    int kclusters;
    int nprobe;
    int M;
    int nbits;
    int r;
    
    // Coarse quantization
    std::vector<std::vector<double>> centroids;
    std::vector<std::vector<int>> inverted_lists;
    
    // Product Quantization
    int subvector_dim;
    std::vector<std::vector<std::vector<double>>> pq_codebooks;
    std::vector<std::vector<int>> pq_codes;
    
    // Helper functions
    int find_nearest_centroid(const std::vector<T>& point);
    std::vector<int> find_nearest_centroids(const std::vector<T>& point, int num_centroids);
    std::vector<double> compute_res(const std::vector<double>& point, const std::vector<double>& centroid);
    std::vector<int> encode_res(const std::vector<double>& residual);
    double compute_asymmetric_distance(const std::vector<double>& query_res, const std::vector<int>& pq_code);
    
public:
    // Constructor
    IVFPQ(const std::vector<std::vector<T>>& all_points,
          int n1, int kclusters1, int nprobe1, int M1, int nbits1, int r1, int seed);
    
    // Query methods
    std::vector<search::point_distance> n_nearest_neighbors(const std::vector<T>& q);
    std::vector<search::point_distance> range_search(const std::vector<T>& q, int r_param = -1);
};

} // namespace ivfpq

#include "ivfpq_template.tpp"

<<<<<<< HEAD
#endif // IVFPQ_H
=======
#endif // IVFPQ_H
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
