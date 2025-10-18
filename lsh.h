#include <vector>
#include <unordered_map>
#include <random>
#include <iostream>

using namespace std;

class lsh {
public:
    lsh(int dim, float w, int k, int l, int rseed);
    ~lsh();
    int gp_hash(const vector<unsigned char>& point, int table_index, int n);
    int hash(const vector<unsigned char>& point, int hash_function, int table_index);
    void printparameters();
private:
    vector<vector<vector<float>>> v;
    vector<vector<float>> t; // random offset
    int dimensions;
    float w; // bucket width
    int k; // number of hash functions per table
    int l; // number of hash tables
    int rseed;
    vector<unordered_map<int, vector<vector<unsigned char>>>> hash_tables;
    
    // Random number generators
    normal_distribution<double> distribution;
    uniform_real_distribution<double> uniform;
    default_random_engine generator;
};