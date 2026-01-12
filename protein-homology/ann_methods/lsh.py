import numpy as np
from .base import ANN
from collections import defaultdict

class EuclideanLSH(ANN):
    def __init__(self, vectors, ids, k_hash, L_tables, w):
        super().__init__("Euclidean LSH", vectors, ids)
        self.k_hash = k_hash
        self.L_tables = L_tables
        self.w = w # window size
        
        
        self.projections = np.random.randn(self.L_tables, self.k_hash, self.dimension) # projections are L tables with k_hash random projection vectors
        
        self.offsets = np.random.rand(self.L_tables, self.k_hash) * self.w # offsets are L tables with k_hash random offsets
        
        self.hash_tables = [defaultdict(list) for _ in range(self.L_tables)]

    def _hash(self, vector, table_idx):
        #computes the hash for a vector for a specific table
        projections = self.projections[table_idx]
        offsets = self.offsets[table_idx]
        
        #projecting vector and apply offset
        projected = np.dot(vector, projections.T) + offsets
        
        #separate using the window size w
        return tuple(np.floor(projected / self.w).astype(int))

    def fit(self):
        #builds the LSH hash tables
        print(f"Building {self.L_tables} hash tables for LSH...")
        for i, vector in enumerate(self.vectors):
            for l in range(self.L_tables):
                h = self._hash(vector, l)
                self.hash_tables[l][h].append(i) # Store index of vector
        self.index = self.hash_tables
        print("LSH build complete.")
        
    def query(self, query_vector, k):
        #query for k nearest neighbors
        if self.index is None:
            raise RuntimeError("Index has not been built. Call fit() first.")
        
        candidate_indices = set()
        for l in range(self.L_tables):
            h = self._hash(query_vector, l)
            if h in self.hash_tables[l]:
                candidate_indices.update(self.hash_tables[l][h])
        
        #if there aren't any candidates it returns no results
        if not candidate_indices:
            return [], []
            
        #calculating exact distances for candidates
        candidate_indices = list(candidate_indices)
        candidate_vectors = self.vectors[candidate_indices]
        distances = np.linalg.norm(candidate_vectors - query_vector, axis=1)
        
        
        num_results = min(k, len(candidate_indices))
        top_k_indices_local = np.argsort(distances)[:num_results] # top k neighbors
        
        neighbor_indices = np.array(candidate_indices)[top_k_indices_local]
        neighbor_ids = self.ids[neighbor_indices].tolist()
        neighbor_distances = distances[top_k_indices_local].tolist()
        
        return neighbor_ids, neighbor_distances