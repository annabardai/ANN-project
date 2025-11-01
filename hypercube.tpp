#ifndef HYPERCUBE_TEMPLATE_TPP
#define HYPERCUBE_TEMPLATE_TPP

namespace hypercube {

// Constructor
template<typename T>
Hypercube<T>::Hypercube(const std::vector<std::vector<T>>& all_points,
                        int n1, int m1, int dimensions1, int k1, double w1, int r1, int probes1, int seed) {
    number_of_points = all_points.size();
    dimensions = dimensions1;
    all_p = all_points;

    f.resize(number_of_points, std::vector<int>(k1));
    fq.resize(k1);

    n = n1; m = m1; k = k1; r = r1; probes = probes1; w = w1;

    rng = std::mt19937(seed);

    // Generate k Gaussian vectors and k offsets for LSH
    hash_v_vectors = lsh_utils::generate_random_gaussian_vectors(k, dimensions, rng);
    hash_t_values = lsh_utils::generate_random_uniform_offsets(k, w, rng);

    // Compute hashes for all points
    hash_table(w, number_of_points, k, nullptr);

    // Build mapping from vertex ID to points
    for (int j = 0; j < number_of_points; ++j) {
        unsigned long vertex_id = compute_vertex_id(f[j]);
        vertex_to_points[vertex_id].push_back(j);
    }
}

// Hash mapping
template<typename T>
int Hypercube<T>::check_h10(int h) {
    auto it = map_h_to_binary.find(h);
    if (it != map_h_to_binary.end()) return it->second;

    std::hash<int> hasher;
    int ret = hasher(h) & 1; // map to 0 or 1
    map_h_to_binary[h] = ret;
    return ret;
}

// Vertex ID
template<typename T>
unsigned long Hypercube<T>::compute_vertex_id(const std::vector<int>& f_values) {
    unsigned long id = 0;
    for (int i = 0; i < k && i < 64; ++i)
        if (f_values[i] == 1) id |= (1UL << i);
    return id;
}

// Hash table computation
template<typename T>
void Hypercube<T>::hash_table(int w_param, int n_points, int k_hashes, const std::vector<T>* q) {
    for (int j = 0; j < n_points; ++j) {
        for (int i = 0; i < k_hashes; ++i) {
            const std::vector<double>& v = hash_v_vectors[i];
            double t = hash_t_values[i];
            int hash_value = q == nullptr ? 
                lsh_utils::compute_lsh_hash(all_p[j], v, t, w_param) :
                lsh_utils::compute_lsh_hash(*q, v, t, w_param);

            if (q == nullptr) f[j][i] = check_h10(hash_value);
            else fq[i] = check_h10(hash_value);
        }
    }
}

// Visited vector size
template<typename T>
unsigned long Hypercube<T>::compute_visited_size() const {
    unsigned long size = 1;
    int limit = std::min(k, 20);
    for (int i = 0; i < limit; ++i) size *= 2;
    return size;
}

// Generate vertices at specific Hamming distance
template<typename T>
void Hypercube<T>::generate_vertices_at_distance(unsigned long base_vertex, int distance, int k_bits,
                                   std::vector<unsigned long>& probe_order,
                                   std::vector<bool>& visited) {
    if (distance == 0 || distance > k_bits) return;

    std::vector<int> bit_positions(distance);
    for (int i = 0; i < distance; ++i) bit_positions[i] = i;

    while (true) {
        unsigned long vertex = base_vertex;
        for (int pos : bit_positions) vertex ^= (1UL << pos);
        
        if (vertex < visited.size() && !visited[vertex]) {
            visited[vertex] = true;
            probe_order.push_back(vertex);
        } else if (vertex >= visited.size()) {
            probe_order.push_back(vertex);
        }

        int i = distance - 1;
        while (i >= 0 && bit_positions[i] == k_bits - distance + i) --i;
        if (i < 0) break;
        
        ++bit_positions[i];
        for (int j = i + 1; j < distance; ++j) bit_positions[j] = bit_positions[j - 1] + 1;
    }
}

// Candidate collection
template<typename T>
std::vector<int> Hypercube<T>::collect_candidates(const std::vector<unsigned long>& probe_sequence) const {
    std::vector<int> candidates;
    std::unordered_set<int> seen;

    for (unsigned long vertex_id : probe_sequence) {
        auto it = vertex_to_points.find(vertex_id);
        if (it != vertex_to_points.end()) {
            for (int idx : it->second) {
                if (seen.insert(idx).second && candidates.size() < static_cast<size_t>(m))
                    candidates.push_back(idx);
            }
        }
    }
    return candidates;
}

// Probe sequence generation
template<typename T>
std::vector<unsigned long> Hypercube<T>::gen_prob_seq(unsigned long query_vertex) {
    std::vector<unsigned long> probe_order{query_vertex};

    unsigned long size = compute_visited_size();
    std::vector<bool> visited(size, false);
    if (query_vertex < size) visited[query_vertex] = true;

    for (int hamming_dist = 1; hamming_dist <= k; ++hamming_dist) {
        if (static_cast<int>(probe_order.size()) >= probes) break;
        generate_vertices_at_distance(query_vertex, hamming_dist, k, probe_order, visited);
    }

    return probe_order;
}

// Candidate preparation (DRY)
template<typename T>
std::vector<std::vector<double>> Hypercube<T>::prepare_candidates(const std::vector<T>& q,
                                                                  std::vector<int>& candidate_indices) {
    // Hash query and generate probe sequence
    hash_table(w, 1, k, &q);
    unsigned long query_vertex = compute_vertex_id(fq);
    std::vector<unsigned long> probe_sequence = gen_prob_seq(query_vertex);

    // Collect candidate indices
    candidate_indices = collect_candidates(probe_sequence);
    if (candidate_indices.empty()) return {};

    // Convert to double vector for search routines
    std::vector<std::vector<double>> candidate_points;
    candidate_points.reserve(candidate_indices.size());
    for (int idx : candidate_indices)
        candidate_points.emplace_back(all_p[idx].begin(), all_p[idx].end());

    return candidate_points;
}

// Nearest neighbors
template<typename T>
std::vector<search::point_distance> Hypercube<T>::n_nearest_neighbors(const std::vector<T>& q) {
    std::vector<int> candidate_indices;
    std::vector<std::vector<double>> candidate_points = prepare_candidates(q, candidate_indices);
    if (candidate_points.empty()) return {};

    std::vector<double> q_double(q.begin(), q.end());
    std::vector<search::point_distance> results =
        search::nearest_neighbors(candidate_points, q_double, n, 2);

    for (size_t i = 0; i < results.size(); ++i)
        results[i].point = candidate_indices[results[i].point];

    return results;
}

// Range search
template<typename T>
std::vector<search::point_distance> Hypercube<T>::range_search(const std::vector<T>& q, int r_param) {
    if (r_param > 0) r = r_param;

    std::vector<int> candidate_indices;
    std::vector<std::vector<double>> candidate_points = prepare_candidates(q, candidate_indices);
    if (candidate_points.empty()) return {};

    std::vector<double> q_double(q.begin(), q.end());
    std::vector<search::point_distance> results =
        search::range_search(candidate_points, q_double, static_cast<double>(r), 2);

    for (size_t i = 0; i < results.size(); ++i)
        results[i].point = candidate_indices[results[i].point];

    return results;
}

} // namespace hypercube

#endif // HYPERCUBE_TEMPLATE_TPP
