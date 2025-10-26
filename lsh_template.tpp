#include <cmath>
#include <set>
#include <algorithm>
#include <iostream>

template<typename T>
lsh<T>::lsh(int dim, float w_val, int k_val, int l_val, int rseed_val)
    : dimensions(dim), w(w_val), k(k_val), l(l_val), rseed(rseed_val),
      generator(rseed_val), normal_dist(0.0,1.0), uniform_dist(0.0,w_val) {

    // Step 1: Random vectors for hash functions
    v.resize(l);
    for(int i=0;i<l;i++){
        v[i].resize(k);
        for(int j=0;j<k;j++){
            v[i][j].resize(dimensions);
            for(int d=0;d<dimensions;d++)
                v[i][j][d] = normal_dist(generator);
        }
    }

    t.resize(l, vector<float>(k));
    for(int i=0;i<l;i++)
        for(int j=0;j<k;j++)
            t[i][j] = uniform_dist(generator);

    r.resize(l);
    uniform_int_distribution<unsigned int> r_dist(1, M-1);
    for(int i=0;i<l;i++){
        r[i].resize(k);
        for(int j=0;j<k;j++)
            r[i][j] = r_dist(generator);
    }

    hash_tables.resize(l);

    cout << "LSH initialized with " << dimensions << " dimensions.\n";
}

// Single hash function h_i
template<typename T>
int lsh<T>::hash(const vector<T>& point, int hash_function, int table_index){
    float dot = 0;
    for(int i=0;i<dimensions;i++)
        dot += point[i] * v[table_index][hash_function][i];
    return int(floor((dot + t[table_index][hash_function])/w));
}

// Compute combined ID from k hash functions
template<typename T>
long lsh<T>::compute_ID(const vector<T>& point, int table_index){
    long ID=0;
    for(int i=0;i<k;i++)
        ID = (ID + r[table_index][i]*hash(point,i,table_index)) % M;
    if(ID<0) ID += M;
    return ID;
}

// Compute g(p) = ID mod table size
template<typename T>
int lsh<T>::gp_hash(const vector<T>& point, int table_index, int n){
    return compute_ID(point,table_index) % n;
}

// Print parameters for debugging
template<typename T>
void lsh<T>::printparameters(){
    cout << "Dimensions: " << dimensions << "\n";
    cout << "Bucket width w: " << w << "\n";
    cout << "Hash functions per table k: " << k << "\n";
    cout << "Number of tables l: " << l << "\n";
    cout << "Random offset t[0][0]: " << t[0][0] << "\n";
}

// Index a dataset
template<typename T>
void lsh<T>::index(const vector<vector<T>>& data){
    dataset = data;
    for(int idx=0; idx<data.size(); idx++){
        for(int table=0; table<l; table++){
            long ID = compute_ID(data[idx], table);
            long hash_val = ID % data.size();
            hash_tables[table][hash_val].push_back({idx, ID});
        }
    }
}

// Index dataset from unsigned char
template<typename T>
void lsh<T>::index(const vector<vector<unsigned char>>& data){
    dataset.resize(data.size(), vector<T>(dimensions));
    for(int i=0;i<data.size();i++)
        for(int j=0;j<dimensions;j++)
            dataset[i][j] = static_cast<T>(data[i][j]);
    index(dataset);
}

// k-NN query
template<typename T>
vector<int> lsh<T>::query_knn(const vector<T>& query, int N){
    set<int> candidates;

    // Step 1: Collect candidates from hash tables
    for(int table=0; table<l; table++){
        long query_ID = compute_ID(query, table);
        long hash_val = query_ID % dataset.size();
        if(hash_tables[table].count(hash_val)){
            for(auto &[idx, ID] : hash_tables[table][hash_val])
                if(ID == query_ID)
                    candidates.insert(idx);
        }
    }

    // Step 2: Compute distances
    vector<double> q(query.begin(), query.end());
    vector<pair<double,int>> distances;
    for(int idx : candidates){
        vector<double> p(dataset[idx].begin(), dataset[idx].end());
        distances.push_back({distance::distance(q,p,2), idx});
    }

    // Step 3: Sort and select top N
    sort(distances.begin(), distances.end());
    vector<int> result;
    for(int i=0; i<min(N,int(distances.size())); i++)
        result.push_back(distances[i].second);

    return result;
}

// Range search: return all points within distance R
template<typename T>
vector<int> lsh<T>::range_search(const vector<T>& query, float R){
    set<int> candidates;
    for(int table=0; table<l; table++){
        long query_ID = compute_ID(query, table);
        long hash_val = query_ID % dataset.size();
        if(hash_tables[table].count(hash_val)){
            for(auto &[idx, ID] : hash_tables[table][hash_val])
                if(ID == query_ID)
                    candidates.insert(idx);
        }
    }

    vector<double> q(query.begin(), query.end());
    vector<int> result;
    for(int idx : candidates){
        vector<double> p(dataset[idx].begin(), dataset[idx].end());
        if(distance::distance(q,p,2) <= R)
            result.push_back(idx);
    }
    return result;
}

template<typename T>
vector<int> lsh<T>::brute_force_knn(const vector<T>& query, int N){
    vector<double> q(query.begin(), query.end());
    vector<pair<double,int>> distances;
    for(int i=0;i<dataset.size();i++){
        vector<double> p(dataset[i].begin(), dataset[i].end());
        distances.push_back({distance::distance(q,p,2), i});
    }

    sort(distances.begin(), distances.end());
    vector<int> result;
    for(int i=0;i<min(N,int(distances.size())); i++)
        result.push_back(distances[i].second);

    return result;
}
