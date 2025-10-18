#include "lsh.h"
#include <random>
#include <cmath>

lsh::lsh(int dim, float w_val, int k_val, int l_val, int rseed_val) 
    : dimensions(dim), w(w_val), k(k_val), l(l_val), rseed(rseed_val),
      distribution(0.0, 1.0),  // Initialize distribution
      uniform(0.0, w_val),     // Initialize uniform distribution
      generator(rseed_val) {   // Initialize generator with seed
    
    // Initialize random vector v
    v.resize(dimensions);
    for (int i = 0; i < dimensions; i++) {
        v[i] = distribution(generator);
    }
    
    // Initialize random offset t
    t = uniform(generator);
    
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
    cout << "Random offset (t): " << t << endl;
    for (int i = 0; i < 40; i++){
        cout << "Random vector (v): " << i << "is:" << v[i] << endl;
    }
}
int lsh::hash(const vector<unsigned char>& point) {
    float dot_product = 0.0;
    for (int i = 0; i < this->dimensions; i++) {
        dot_product += point[i] * this->v[i];
    }
    return floor((dot_product + this->t) / this->w);
}