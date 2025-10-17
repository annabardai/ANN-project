#include "distance.h"
#include <iostream>

class lsh{
    public:
        lsh(int dim, float w, int k, int l, int rseed){
            int dimensions = dim;
            float w = w; //bucket width 
            int k = k; //no of hash functions
            int l = l; //no of hash tables
            int rseed = rseed; //random seed

        };
        ~lsh(){
            
        };
        int hash(lsh self, vector<unsigned char> point) {
            float dot_product = 0.0;
            for (int i = 0; i < dimensions; i++) {
                dot_product += point[i] * (float) v[i];
            }
            return floor((dot_product + t) / w);
        };
    private:
        vector<float> v;
        float t;
        int dimensions;
        float w; 
        int k; 
        int l; 
        int rseed;

};

