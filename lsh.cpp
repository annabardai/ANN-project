#include "lsh.h"
#include <random>
#include <cmath>

lsh::lsh(int dim, float w_val, int k_val, int l_val, int rseed_val) 
    : dimensions(dim), w(w_val), k(k_val), l(l_val), rseed(rseed_val),
      distribution(0.0, 1.0),  // Initialize distribution
      uniform(0.0, w_val),     // Initialize uniform distribution
      generator(rseed_val) {   // Initialize generator with seed
    
    // Initialize random vector v
    v.resize(l);
    for (int i = 0; i < l; i++) {
        v[i].resize(k);
        for (int j = 0; j < k; j++) {
            v[i][j].resize(dimensions);
            for (int d = 0; d < dimensions; d++) {
                v[i][j][d] = distribution(generator);
            }
        }
    }
    // Initialize random offset t
    t.resize(l);
    for (int i = 0; i < l; i++) {
        t[i].resize(k);
        for (int j = 0; j < k; j++) {
            
            t[i][j] = uniform(generator);
            
        }
    }
    //initialize r coefficients
   r.resize(l);
   uniform_int_distribution<unsigned int> r_dist(1, M - 1);
    for (int i = 0; i < l; ++i) {
        r[i].resize(k);
        for (int j = 0; j < k; ++j) {
            r[i][j] = r_dist(generator);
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
        dot_product += point[i] * this->v[table_index][hash_function][i];
    }
    return floor((dot_product + this->t[table_index][hash_function]) / this->w);
}

int lsh::gp_hash(const vector<unsigned char>& point, int table_index, int n) {
    // g(p) = (Σ r_i * h_i(p)) mod M
    // Combine k hash functions into one g

    unsigned int hash_value = 0;
    for (int i = 0; i < this->k; i++) {
        unsigned int h = static_cast<unsigned int>(this->hash(point, i, table_index));
        // Multiply by the random coefficient and take modulo M to avoid overflow
        unsigned int term = (static_cast<unsigned long long>(this->r[table_index][i]) * h) % M;

        hash_value = (hash_value + term) % M;
    }
    return hash_value % (n / w);
}
