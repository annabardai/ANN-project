#ifndef HYPERCUBE_H
#define HYPERCUBE_H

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
    int number_of_points;                // Number of points
    int dimensions;                      // Dimensionality of each point
    
    int k;        // Number of hash functions (dimension of hypercube)
    int m;        // Maximum number of candidate points to check
    int n;        // Number of nearest neighbors to return
    int probes;   // Maximum number of hypercube vertices to probe
    double w;     // Window width for hash functions
    int r;        // Range search radius
    
    std::vector<std::vector<double>> hash_v_vectors; // k random Gaussian vectors for hash functions
    std::vector<double> hash_t_values;               // k random offsets for hash functions
    
    std::vector<std::vector<int>> f; // Hash outputs for all points mapped to {0,1}
    std::vector<int> fq;              // Hash outputs for query point mapped to {0,1}
    
    std::unordered_map<int, int> map_h_to_binary; // Maps hash function values to {0,1}
    std::unordered_map<unsigned long, std::vector<int>> vertex_to_points; // Maps vertex IDs to points
    
    std::mt19937 rng; // Random number generator
    
    // Maps a hash value to 0 or 1 consistently
    int check_h10(int h);

    // Computes hash values for all points or a single query point
    void hash_table(int w, int n, int k, const std::vector<T>* q);

    // Converts a vector of binary hash outputs to a single vertex ID
    unsigned long compute_vertex_id(const std::vector<int>& f_values);

    // Computes the size of the visited vector (2^min(k, 20))
    unsigned long compute_visited_size() const;

    // Collects up to M unique candidate points from a sequence of vertices
    std::vector<int> collect_candidates(const std::vector<unsigned long>& probe_sequence) const;

    // Generates the sequence of vertices to probe for a given query vertex
    std::vector<unsigned long> gen_prob_seq(unsigned long query_vertex);

    // Prepares candidate points and indices for any search
    std::vector<std::vector<double>> prepare_candidates(const std::vector<T>& q,
                                                        std::vector<int>& candidate_indices);
    void generate_vertices_at_distance(unsigned long base_vertex, int distance, int k_bits,
                                   std::vector<unsigned long>& probe_order,
                                   std::vector<bool>& visited);
public:
    // Constructs the Hypercube with dataset and parameters
    explicit Hypercube(const std::vector<std::vector<T>>& all_points,
                       int n1, int m1, int dimensions1, int k1, 
                       double w1, int r1, int probes1, int seed);

    // Returns the n nearest neighbors to query point q
    std::vector<search::point_distance> n_nearest_neighbors(const std::vector<T>& q);

    // Returns all points within radius r_param of query point q
    std::vector<search::point_distance> range_search(const std::vector<T>& q, int r_param = -1);
};

// Generates all vertices at a specific Hamming distance from a base vertex


} // namespace hypercube

#include "hypercube_template.tpp"

#endif // HYPERCUBE_H
