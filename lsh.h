#include <vector>
#include <unordered_map>
#include <random>
#include <iostream>

using namespace std;

class lsh {
public:
    lsh(int dim, float w, int k, int l, int rseed);
    ~lsh();
    
    int hash(const vector<unsigned char>& point);
    void printparameters();
private:
    vector<float> v;
    float t; // random offset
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