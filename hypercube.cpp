#include "hypercube.h"

namespace hypercube {

Hypercube::Hypercube(const std::vector<std::vector<double>>& all_points,
                     int n1, int m1, int dimensions1, int k1, double w1, int r1, int probes1, int seed) {
    // Copy all input points
    number_of_points = all_points.size();
    dimensions = dimensions1;

    // Store all input points as-is
    all_p = all_points;

    // Initialize f matrix
    f.resize(number_of_points, std::vector<int>(k1));
    fq.resize(k1);

    // Set parameters
    m = m1;
    k = k1;
    r = r1;
    probes = probes1;
    n = n1;
    w = w1;  // FIX: Use the passed w parameter instead of generating random value

    // Set random seed for reproducibility
    srand(seed);

    // Initialize random number generator
    std::mt19937 generator(seed);

    // FIX: Generate and store hash function parameters (v vectors and t values) ONCE at construction
    // Use shared LSH utilities for consistent parameter generation
    hash_v_vectors = lsh_utils::generate_random_gaussian_vectors(k, dimensions, generator);
    hash_t_values = lsh_utils::generate_random_uniform_offsets(k, w, generator);

    // Create hash table using the stored hash function parameters
    hash_table(w, number_of_points, k, nullptr);
}

int Hypercube::check_h10(int h) {
    auto it = map_h_to_binary.find(h);

    if (it != map_h_to_binary.end()) {
        return it->second;
    } else {
        // Element not found, do "coin flip" to set it to 0 or 1
        // Use rand() (which is now seeded in constructor) for the coin flip
        int ret = rand() % 2;
        map_h_to_binary[h] = ret;
        return ret;
    }
}

void Hypercube::hash_table(int w, int n, int k, const std::vector<double>* q) {
    // FIX: Use stored hash function parameters instead of generating new ones
    // This ensures consistent hashing across construction and query time
    std::vector<std::vector<int>> h(n, std::vector<int>(k));

    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < k; ++i) {
            // FIX: Use the pre-computed v vector and t value from construction
            const std::vector<double>& v = hash_v_vectors[i];
            double t = hash_t_values[i];
            int hash_value;

            if (q == nullptr) {
                // No query point given - hash a data point
                // Use shared LSH hash function
                hash_value = lsh_utils::compute_lsh_hash(all_p[j], v, t, w);
            } else {
                // Query point given - hash the query
                // Use shared LSH hash function
                hash_value = lsh_utils::compute_lsh_hash(*q, v, t, w);
            }

            h[j][i] = hash_value;

            if (q == nullptr) {
                // Store f value for data point
                f[j][i] = check_h10(h[j][i]);
            } else {
                // Store f value for query
                fq[i] = check_h10(h[j][i]);
            }
        }
    }
}

std::vector<search::point_distance> Hypercube::n_nearest_neighbors(const std::vector<double>& q) {
    // Use query vector as-is
    hash_table(w, 1, k, &q);

    std::vector<int> number_of_index_equal;
    std::vector<search::point_distance> point_dist;
    int check_m = 0;
    int count_max = 0;

    // Track which points have already been added to avoid duplicates
    std::vector<bool> added(number_of_points, false);

    // DEBUG: Print query hash
    static int query_count = 0;
    if (query_count == 0) {
        std::cout << "DEBUG Query 0 fq: ";
        for (int i = 0; i < k; ++i) {
            std::cout << fq[i];
        }
        std::cout << std::endl;

        // Print first few training point hashes
        std::cout << "DEBUG First 5 training point f values:" << std::endl;
        for (int j = 0; j < std::min(5, number_of_points); ++j) {
            std::cout << "  Point " << j << ": ";
            for (int i = 0; i < k; ++i) {
                std::cout << f[j][i];
            }
            std::cout << std::endl;
        }
    }

    // Find points within probes and m limits
    while (count_max <= probes && check_m < m) {
        for (int j = 0; j < number_of_points && check_m < m; ++j) {
            // Skip if already added
            if (added[j]) continue;

            int count = 0;
            for (int i = 0; i < k; ++i) {
                if (fq[i] != f[j][i]) {
                    count++;
                }
            }

            if (count <= count_max) {
                number_of_index_equal.push_back(j);
                added[j] = true;
                check_m++;
            }
        }
        count_max++;
    }

    if (query_count == 0) {
        std::cout << "DEBUG: Found " << number_of_index_equal.size() << " candidates for query 0" << std::endl;
        if (!number_of_index_equal.empty()) {
            std::cout << "DEBUG: First 5 candidate indices: ";
            for (size_t i = 0; i < std::min(size_t(5), number_of_index_equal.size()); ++i) {
                std::cout << number_of_index_equal[i] << " ";
            }
            std::cout << std::endl;
        }
    }
    query_count++;

    if (number_of_index_equal.empty()) {
        std::cout << "No close point with q." << std::endl;
        return point_dist;
    }
    
    // Build candidate points vector
    std::vector<std::vector<double>> candidate_points;
    for (size_t i = 0; i < number_of_index_equal.size(); ++i) {
        candidate_points.push_back(all_p[number_of_index_equal[i]]);
    }

    // Use search::nearest_neighbors with L2 norm (dimension=2)
    std::vector<search::point_distance> results =
        search::nearest_neighbors(candidate_points, q, n, 2);
    
    // Map back to original indices
    for (size_t i = 0; i < results.size(); ++i) {
        results[i].point = number_of_index_equal[results[i].point];
    }
    
    return results;
}

std::vector<search::point_distance> Hypercube::range_search(const std::vector<double>& q, int r_param) {
    // Use query vector as-is
    hash_table(w, 1, k, &q);

    std::vector<int> number_of_index_equal;
    std::vector<search::point_distance> point_dist;

    if (r_param > 0) {
        r = r_param; // Set different radius
    }

    int check_m = 0;
    int count_max = 0;

    // Track which points have already been added to avoid duplicates
    std::vector<bool> added(number_of_points, false);

    while (count_max <= probes && check_m < m) {
        for (int j = 0; j < number_of_points && check_m < m; ++j) {
            // Skip if already added
            if (added[j]) continue;

            int count = 0;
            for (int i = 0; i < k; ++i) {
                if (fq[i] != f[j][i]) {
                    count++;
                }
            }

            if (count <= count_max) {
                number_of_index_equal.push_back(j);
                added[j] = true;
                check_m++;
            }
        }
        count_max++;
    }
    
    if (number_of_index_equal.empty()) {
        std::cout << "No close point with q." << std::endl;
        return point_dist;
    }
    
    // Build candidate points vector
    std::vector<std::vector<double>> candidate_points;
    for (size_t i = 0; i < number_of_index_equal.size(); ++i) {
        candidate_points.push_back(all_p[number_of_index_equal[i]]);
    }

    // Use search::range_search with L2 norm (dimension=2)
    std::vector<search::point_distance> results =
        search::range_search(candidate_points, q, static_cast<double>(r), 2);
    
    // Map back to original indices
    for (size_t i = 0; i < results.size(); ++i) {
        results[i].point = number_of_index_equal[results[i].point];
    }
    
    return results;
}

} // namespace hypercube