#include <vector>
#include <unordered_map>
#include <random>
#include <iostream>
#include <string>

using namespace std;
template<typename T>
class lsh {
public:
    lsh(int dim, float w, int k, int l, int rseed);
    ~lsh();
    int gp_hash(const vector<T>& point, int table_index, int n);
    int hash(const vector<T>& point, int hash_function, int table_index);
    void printparameters();
    long compute_ID(const vector<T>& point, int table_index);
    void index(const vector<vector<unsigned char>>& data);
    void index(const vector<vector<T>>& data);
    vector<int> query_knn(const vector<T>& query, int N);
    vector<int> range_search(const vector<T>& query, float R);
    vector<int> brute_force_knn(const vector<T>& query, int N);
private:
    vector<vector<vector<float>>> v; // random vectors for h
    vector<vector<float>> t; // random offset
    vector<vector<long>> r; // random r coefficients
    int dimensions; // vector dimensions
    float w; // bucket width
    int k; // number of hash functions per table, per g
    int l; // number of hash tables
    int rseed; // random seed
    // vector<unordered_map<int, vector<vector<unsigned char>>>> hash_tables;
    // vector<unordered_map<long, vector<int>>> hash_tables;
    // Using pair to store both index and ID for querying trick
    vector<unordered_map<long, vector<pair<int, long>>>> hash_tables;
    vector<vector<T>> dataset;
    
    // Random number generators
    normal_distribution<double> normal_dist;
    uniform_real_distribution<double> uniform_dist;
    default_random_engine generator;
    unsigned int M = 4294967295;
};

#include "lsh_template.tpp"
