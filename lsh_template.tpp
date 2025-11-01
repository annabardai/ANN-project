#include <cmath>
#include <set>
#include <algorithm>
#include <iostream>


//lsh implementation 
template<typename T>
lsh<T>::lsh(int dim, float w_val, int k_val, int l_val,
            int rseed_val, int probe_radius_val)
    : dimensions(dim), w(w_val), k(k_val), l(l_val),
      rseed(rseed_val), probe_radius(probe_radius_val),
      generator(rseed_val), normal_dist(0.0, 1.0), uniform_dist(0.0, w_val) {

    //generate k random vectors and offsets for each of the l hash tables
    v.resize(l);
    for (int i = 0; i < l; i++) {
        std::vector<std::vector<double>> gaussian_vecs =
            lsh_utils::generate_random_gaussian_vectors(k, dimensions, generator);

        v[i].resize(k);
        for (int j = 0; j < k; j++) {
            v[i][j].resize(dimensions);
            for (int d = 0; d < dimensions; d++)
                v[i][j][d] = static_cast<float>(gaussian_vecs[j][d]);
        }
    }

    // Step 2: Generate random uniform offsets in [0, w)
    t.resize(l, std::vector<float>(k));
    for (int i = 0; i < l; i++) {
        std::vector<double> offsets =
            lsh_utils::generate_random_uniform_offsets(k, w_val, generator);
        for (int j = 0; j < k; j++)
            t[i][j] = static_cast<float>(offsets[j]);
    }

    // Step 3: Generate random integer coefficients for ID combination
    // These are used to combine k hash values into one long ID (mod M).
    r.resize(l);
    std::uniform_int_distribution<unsigned int> r_dist(1, M - 1);
    for (int i = 0; i < l; i++) {
        r[i].resize(k);
        for (int j = 0; j < k; j++)
            r[i][j] = r_dist(generator);
    }

    // Step 4: Initialize hash tables (one per LSH family)
    hash_tables.resize(l);

    std::cout << "LSH initialized with " << dimensions << " dimensions.\n";
}

template<typename T>
lsh<T>::~lsh() {
    // Default destructor: STL containers automatically free memory
}


//  Compute a single hash function h_i for a given vector and table
//  h_i(p) = floor((v_i · p + t_i) / w)
template<typename T>
int lsh<T>::hash(const std::vector<T>& point, int hash_function, int table_index) {
    // Convert template type T to double for computation
    std::vector<double> v_double(dimensions);
    for (int i = 0; i < dimensions; i++)
        v_double[i] = static_cast<double>(v[table_index][hash_function][i]);

    // shared hash computation utility
    return lsh_utils::compute_lsh_hash(point, v_double,
                                       static_cast<double>(t[table_index][hash_function]),
                                       static_cast<double>(w));
}


//  Combine k individual hash values into one global hash ID per table
//  ID = (Sum r_i * h_i(p)) mod M
template<typename T>
long lsh<T>::compute_ID(const std::vector<T>& point, int table_index) {
    long ID = 0;
    for (int i = 0; i < k; i++)
        ID = (ID + r[table_index][i] * hash(point, i, table_index)) % M;
    if (ID < 0) ID += M; // ensure positive ID
    return ID;
}


//  Compute g(p) = ID mod table_size
template<typename T>
int lsh<T>::gp_hash(const std::vector<T>& point, int table_index, int n) {
    return compute_ID(point, table_index) % n;
}


//  Display LSH configuration for debugging
template<typename T>
void lsh<T>::printparameters() {
    std::cout << "Dimensions: " << dimensions << "\n";
    std::cout << "Bucket width w: " << w << "\n";
    std::cout << "Hash functions per table (k): " << k << "\n";
    std::cout << "Number of tables (l): " << l << "\n";
    std::cout << "Probe radius: " << probe_radius
              << " (checks " << (2 * probe_radius + 1)
              << " buckets per table)\n";
    std::cout << "Example random offset t[0][0]: " << t[0][0] << "\n";
}


//  Indexing : Hash all dataset points into each hash table
template<typename T>
void lsh<T>::index(const std::vector<std::vector<T>>& data) {
    dataset = data;

    // Define hash table size heuristic (1/8 of dataset size)
    table_size = data.size() / 8;
    if (table_size < 1) table_size = 1;

    // Insert every data point into every hash table
    for (int idx = 0; idx < dataset.size(); idx++) {
        for (int table = 0; table < l; table++) {
            long ID = compute_ID(dataset[idx], table);
            long hash_val = ID % table_size;
            if (hash_val < 0) hash_val += table_size;

            // Store mapping from hash bucket -> (point index, full ID)
            hash_tables[table][hash_val].push_back({idx, ID});
        }
    }
}

//  Helper:compute Euclidean distances for a set of candidate indices
template<typename T>
std::vector<std::pair<double, int>> lsh<T>::compute_candidate_distances(
    const std::vector<T>& query,
    const std::set<int>& candidates
) {
    std::vector<double> q(query.begin(), query.end());
    std::vector<std::pair<double, int>> distances;

    // Compute distance from query -> each candidate point
    for (int idx : candidates) {
        std::vector<double> p(dataset[idx].begin(), dataset[idx].end());
        double dist = distance::distance(q, p, 2); // L2 norm
        distances.push_back({dist, idx});
    }

    return distances;
}

//  Approximate k-Nearest Neighbor (k-NN) query
template<typename T>
std::vector<int> lsh<T>::query_knn(const std::vector<T>& query, int N) {
    std::set<int> candidates;  // unique candidate indices across tables

    // Step 1: Gather candidates from LSH tables
    for (int table = 0; table < l; table++) {
        long query_ID = compute_ID(query, table);
        long hash_val = query_ID % table_size;
        if (hash_val < 0) hash_val += table_size;

        // Explore buckets within probe radius
        for (int probe_offset = -probe_radius; probe_offset <= probe_radius; probe_offset++) {
            long probed_val = (hash_val + probe_offset + table_size) % table_size;

            // Add all points whose stored ID matches the query's ID
            if (hash_tables[table].count(probed_val)) {
                for (auto &[idx, stored_ID] : hash_tables[table][probed_val]) {
                    if (stored_ID == query_ID)
                        candidates.insert(idx);
                }
            }
        }
    }

    // If no candidates found, return empty vector
    if (candidates.empty()) return {};

    // Step 2: Compute distances for all candidate points
    auto distances = compute_candidate_distances(query, candidates);

    // Step 3: Sort by distance and return top N nearest neighbors
    std::sort(distances.begin(), distances.end());

    std::vector<int> result;
    for (int i = 0; i < std::min(N, (int)distances.size()); i++)
        result.push_back(distances[i].second);

    return result;
}


//  Range search: find all points within a radius R of the query
template<typename T>
std::vector<int> lsh<T>::range_search(const std::vector<T>& query, float R) {
    std::set<int> candidates;

    // Step 1: Collect all candidate points from LSH tables
    for (int table = 0; table < l; table++) {
        long query_ID = compute_ID(query, table);
        long hash_val = query_ID % table_size;
        if (hash_val < 0) hash_val += table_size;

        for (int probe_offset = -probe_radius; probe_offset <= probe_radius; probe_offset++) {
            long probed_val = (hash_val + probe_offset + table_size) % table_size;
            if (hash_tables[table].count(probed_val)) {
                for (auto &[idx, stored_ID] : hash_tables[table][probed_val]) {
                    if (stored_ID == query_ID)
                        candidates.insert(idx);
                }
            }
        }
    }

    // Step 2: Compute actual distances for candidate points
    auto distances = compute_candidate_distances(query, candidates);

    // Step 3: Keep only points within radius R
    std::vector<int> result;
    for (auto &[dist, idx] : distances) {
        if (dist <= R)
            result.push_back(idx);
    }

    return result;
}

//  Brute-force k-NN
template<typename T>
std::vector<int> lsh<T>::brute_force_knn(const std::vector<T>& query, int N) {
    std::vector<std::pair<double, int>> distances;

    // Compute distance from query -> every dataset point
    for (size_t i = 0; i < dataset.size(); ++i) {
        std::vector<double> p(dataset[i].begin(), dataset[i].end());
        std::vector<double> q(query.begin(), query.end());
        distances.push_back({distance::distance(q, p, 2), (int)i});
    }

    // Sort and select top N smallest distances
    std::sort(distances.begin(), distances.end());

    std::vector<int> result;
    for (int i = 0; i < std::min(N, (int)distances.size()); i++)
        result.push_back(distances[i].second);

    return result;
}
