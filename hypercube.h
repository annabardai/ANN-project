#ifndef HYPERCUBE_H
#define HYPERCUBE_H

// Hypercube
// Hypercube projects data onto a k'-dimensional binary hypercube.
// Each dimension corresponds to a hash function that maps to {0,1}.
// At query time, it probes nearby vertices by flipping bits.
//
// - k' (kproj): dimensionality of hypercube (2^k' vertices total)
// - M: maximum candidates to check (limits search scope)
// - probes: number of vertices to probe (balances recall vs speed)
// - w: bucket width for hash functions

#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <random>
#include "search.h"
#include "lsh_utils.h"

namespace hypercube {

template<typename T>
class Hypercube {
private:
    std::vector<std::vector<T>> all_p;  // All input points
    int number_of_points;                        // Number of points
    int dimensions;                      // Dimensionality
    
    // Hypercube parameters
    int k;        // Number of hash functions (dimension of hypercube)
    int m;        // Max number of candidate points to check
    int n;        // Number of nearest neighbors to return
    int probes;   // Max number of hypercube vertices to probe
    double w;     // window width
    int r;        // Range search radius
    
    // Hash function parameters
    std::vector<std::vector<double>> hash_v_vectors;  // k random Gaussian vectors
    std::vector<double> hash_t_values;                // k random offsets
    
    // f_i values for each point: f[point_idx][hash_idx] IN {0,1}
    std::vector<std::vector<int>> f;
    
    // f_i values for query point
    std::vector<int> fq;
    
    // Mapping from h_i values to {0,1} 
    std::unordered_map<int, int> map_h_to_binary;
    
    // map vertex_id -> list of point indices at that vertex
    std::unordered_map<unsigned long, std::vector<int>> vertex_to_points;
    
    std::mt19937 rng;
    
    // Helper functions
    int check_h10(int h);
    void hash_table(int w, int n, int k, const std::vector<T>* q);
    unsigned long compute_vertex_id(const std::vector<int>& f_values);
    std::vector<unsigned long> gen_prob_seq(unsigned long query_vertex);
    
public:
    // Constructor
    Hypercube(const std::vector<std::vector<T>>& all_points,
              int n1, int m1, int dimensions1, int k1, 
              double w1, int r1, int probes1, int seed);
    
    // Query methods
    std::vector<search::point_distance> n_nearest_neighbors(const std::vector<T>& q);
    std::vector<search::point_distance> range_search(const std::vector<T>& q, int r_param = -1);
};

} // namespace hypercube

// Include template implementation
#include "hypercube_template.tpp"

#endif // HYPERCUBE_H
