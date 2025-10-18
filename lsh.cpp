#include "lsh.h"
#include <random>
#include <cmath>

lsh::lsh(int dim, float w_val, int k_val, int l_val, int rseed_val) 
    : dimensions(dim), w(w_val), k(k_val), l(l_val), rseed(rseed_val),
      distribution(0.0, 1.0),  // Initialize distribution
      uniform(0.0, w_val),     // Initialize uniform distribution
      generator(rseed_val) {   // Initialize generator with seed
    
    // Initialize random vector v
    v.resize(k);
    for (int i = 0; i < k; i++) {
        v[i].resize(l);
        for (int j = 0; j < l; j++) {
            v[i][j].resize(dimensions);
            for (int d = 0; d < dimensions; d++) {
                v[i][j][d] = distribution(generator);
            }
        }
    }
    // Initialize random offset t
    t.resize(k);
    for (int i = 0; i < k; i++) {
        t[i].resize(l);
        for (int j = 0; j < l; j++) {
            
            t[i][j] = uniform(generator);
            
        }
    }    
    // Initialize hash tables
    hash_tables.resize(l);
    
    cout << "LSH initialized with " << dimensions << " dimensions." << endl;
}

lsh::~lsh() {
    // Destructor - vectors and maps clean themselves up
}
void lsh::printparameters(){
    cout << "Dimensions: " << dimensions << endl;
    cout << "Bucket width (w): " << w << endl;
    cout << "Number of hash functions per table (k): " << k << endl;
    cout << "Number of hash tables (l): " << l << endl;
    cout << "Random seed: " << rseed << endl;
    cout << "Random offset (t): " << t[0][0] << endl;
    for (int i = 0; i < 40; i++){
        cout << "Random vector (v): " << i << "is:" << v[0][0][i] << endl;
    }
}
int lsh::hash(const vector<unsigned char>& point, int hash_function, int table_index) {
    float dot_product = 0.0;
    for (int i = 0; i < this->dimensions; i++) {
        dot_product += point[i] * this->v[hash_function][table_index][i];
    }
    return floor((dot_product + this->t[hash_function][table_index]) / this->w);
}