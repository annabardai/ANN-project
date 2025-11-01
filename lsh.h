#ifndef LSH_H
#define LSH_H


// LSH uses random projections to hash similar points into the same buckets.
// It creates L hash tables, each using k hash functions.
//
// Key parameters:
// - k: number of hash functions per table (higher = fewer false positives)
// - L: number of hash tables (higher = higher recall, more memory)
// - w: bucket width (larger = more points per bucket)

#include <vector>
#include <unordered_map>
#include <random>
#include <iostream>
#include <string>
#include <set>
#include "distance.h"
#include "lsh_utils.h"

using namespace std;

template<typename T>
class lsh {
public:
    lsh(int dim, float w, int k, int l, int rseed, int probe_radius = 1);
    ~lsh();
    int gp_hash(const vector<T>& point, int table_index, int n);
    int hash(const vector<T>& point, int hash_function, int table_index);
    void printparameters();
    long compute_ID(const vector<T>& point, int table_index);
    // void index(const vector<vector<unsigned char>>& data);
    void index(const vector<vector<T>>& data);
    vector<int> query_knn(const vector<T>& query, int N);
    vector<int> range_search(const vector<T>& query, float R);
    std::vector<std::pair<double, int>> compute_candidate_distances(
        const std::vector<T>& query,
        const std::set<int>& candidates
    );
    std::vector<int> brute_force_knn(const std::vector<T>& query, int N);

private:
    vector<vector<vector<float>>> v; // random vectors for h
    vector<vector<float>> t; // random offset
    vector<vector<long>> r; // random r coefficients
    int dimensions; // vector dimensions
    float w; // bucket width
    int k; // number of hash functions per table, per g
    int l; // number of hash tables
    int rseed; // random seed
    int probe_radius; // number of neighboring buckets to probe (multi-probe LSH)
    int table_size; // hash table size (n/8)
    // vector<unordered_map<int, vector<vector<unsigned char>>>> hash_tables;
    // vector<unordered_map<long, vector<int>>> hash_tables;
    // Using pair to store both index and ID for querying trick
    vector<unordered_map<long, vector<pair<int, long>>>> hash_tables;
    vector<vector<T>> dataset;

    // Random number generators
    normal_distribution<double> normal_dist;
    uniform_real_distribution<double> uniform_dist;
    mt19937 generator;

    unsigned int M = 4294967295;
};

#include "lsh_template.tpp"

<<<<<<< HEAD
#endif // LSH_H
=======
#endif // LSH_H
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
