import numpy as np
from .base import ANN

class Hypercube(ANN):
    def __init__(self, vectors, ids, num_bits, probes=3):
        super().__init__("Hypercube", vectors, ids)
        self.num_bits = num_bits
        self.probes = probes       
        self.projections = np.random.randn(self.num_bits, self.dimension)
        self.hash_to_indices = {}

    def _hash(self, vector):
        #projects vector to a binary hash code
        projected = np.dot(vector, self.projections.T)
        return tuple((projected > 0).astype(int))

    def fit(self):
        #maps each vector to a vertex in the hypercube
        print("Building Hypercube index...")
        self.hash_to_indices = {}
        for i, vector in enumerate(self.vectors):
            h = self._hash(vector)
            if h not in self.hash_to_indices:
                self.hash_to_indices[h] = []
            self.hash_to_indices[h].append(i)
        self.index = self.hash_to_indices
        print("Hypercube build complete.")

    
    def query(self, query_vector, k):
        #query for k nearest neighbors by checking nearby vertices
        if self.index is None:
            raise RuntimeError("Index has not been built. Call fit() first.")

        query_hash = self._hash(query_vector)
        
        candidate_indices = set()

        # start with the exact hash match
        if query_hash in self.hash_to_indices:
            candidate_indices.update(self.hash_to_indices[query_hash])

        # probe vertices with small hamming distance
        
        hashes_to_check = {query_hash}
        for hamming_dist in range(1, self.probes + 1): #hamming distance used for initial approximations, not the final results
            new_hashes = set()
            for h in hashes_to_check:
                for i in range(self.num_bits):
                    probe_hash_list = list(h)
                    probe_hash_list[i] = 1 - probe_hash_list[i] # flips the bit
                    probe_hash = tuple(probe_hash_list)
                    if probe_hash in self.hash_to_indices:
                         candidate_indices.update(self.hash_to_indices[probe_hash])
                    new_hashes.add(probe_hash)
            hashes_to_check.update(new_hashes)
            if len(candidate_indices) > k * 5: # stop probing if there are enough candidates
                break

        if not candidate_indices:
            return [], []

        # rank candidates by actual distance
        candidate_indices = list(candidate_indices)
        candidate_vectors = self.vectors[candidate_indices]
        distances = np.linalg.norm(candidate_vectors - query_vector, axis=1) #matrix norm/distance calculation (eucleidean) accross rows

        num_results = min(k, len(candidate_indices))
        top_k_indices_local = np.argsort(distances)[:num_results] #select k closest neighbors

        neighbor_indices = np.array(candidate_indices)[top_k_indices_local]
        neighbor_ids = self.ids[neighbor_indices].tolist()
        neighbor_distances = distances[top_k_indices_local].tolist()

        return neighbor_ids, neighbor_distances