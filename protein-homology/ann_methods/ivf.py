import numpy as np
from .base import ANN
from sklearn.cluster import KMeans
from sklearn.preprocessing import normalize

class IVFFlat(ANN):
    def __init__(self, vectors, ids, n_clusters, n_probes):
        super().__init__("IVF-Flat", vectors, ids)
        self.n_clusters = n_clusters
        self.n_probes = n_probes
        self.kmeans = KMeans(n_clusters=self.n_clusters, random_state=42, n_init='auto')
        self.inverted_index = [[] for _ in range(self.n_clusters)]

    def fit(self):
        #build the IVF index by clustering vectors
        print(f"Building IVF-Flat index with {self.n_clusters} clusters...")
        print("Running KMeans...")
        self.kmeans.fit(self.vectors)
        
        print("Populating inverted index...")
        labels = self.kmeans.labels_
        for i, label in enumerate(labels):
            self.inverted_index[label].append(i)
            
        self.index = self.inverted_index
        print("IVF-Flat build complete.")

    def query(self, query_vector, k):
        #query for k nearest neighbors
        if self.index is None:
            raise RuntimeError("Index has not been built. Call fit() first.")
        
        # Find nearest clusters (probes)
        query_vector_reshaped = query_vector.reshape(1, -1)
        distances_to_centroids = self.kmeans.transform(query_vector_reshaped)[0]
        probe_indices = np.argsort(distances_to_centroids)[:self.n_probes]
        
        candidate_indices = []
        for cluster_idx in probe_indices:
            candidate_indices.extend(self.inverted_index[cluster_idx])
            
        if not candidate_indices:
            return [], []

        # Exact search within candidate vectors
        candidate_vectors = self.vectors[candidate_indices]
        distances = np.linalg.norm(candidate_vectors - query_vector, axis=1)

        num_results = min(k, len(candidate_indices))
        top_k_indices_local = np.argsort(distances)[:num_results]

        neighbor_indices = np.array(candidate_indices)[top_k_indices_local]
        neighbor_ids = self.ids[neighbor_indices].tolist()
        neighbor_distances = distances[top_k_indices_local].tolist()

        return neighbor_ids, neighbor_distances


class IVFPQ(ANN):
    def __init__(self, vectors, ids, n_clusters, n_probes, m_subspaces, n_bits_per_subspace):
        super().__init__("IVF-PQ", vectors, ids)
        self.ivf = IVFFlat(vectors, ids, n_clusters, n_probes)
        
        self.m_subspaces = m_subspaces # Number of subspaces
        self.n_bits = n_bits_per_subspace
        self.k_centroids_pq = 2**self.n_bits # Centroids per subspace
        
        assert self.dimension % self.m_subspaces == 0, "Dimension must be divisible by m_subspaces"
        self.d_sub = self.dimension // self.m_subspaces
        
        self.pq_codebooks = None # To be learned in fit()
        self.pq_codes = None # To be computed in fit()

    def fit(self):
        #build the IVF index and then train PQ codebooks
        
        self.ivf.fit()

        # training Product Quantizer
        print(f"Training Product Quantizer ({self.m_subspaces} subspaces, {self.n_bits} bits each)...")
        self.pq_codebooks = np.empty((self.m_subspaces, self.k_centroids_pq, self.d_sub), dtype=np.float32)
        
        for m in range(self.m_subspaces):
            subspace_vectors = self.vectors[:, m*self.d_sub:(m+1)*self.d_sub]
            pq_kmeans = KMeans(n_clusters=self.k_centroids_pq, random_state=42+m, n_init='auto')
            pq_kmeans.fit(subspace_vectors)
            self.pq_codebooks[m] = pq_kmeans.cluster_centers_

        # encoding all database vectors into PQ codes
        self.pq_codes = np.empty((len(self.vectors), self.m_subspaces), dtype=np.uint8) 
        for i, vec in enumerate(self.vectors):
             for m in range(self.m_subspaces):
                sub_vec = vec[m*self.d_sub:(m+1)*self.d_sub].reshape(1, -1)
                distances = np.linalg.norm(self.pq_codebooks[m] - sub_vec, axis=1)
                self.pq_codes[i, m] = np.argmin(distances)
        
        self.index = {'ivf': self.ivf.index, 'pq': self.pq_codes}
        print("IVF-PQ build complete.")


    def query(self, query_vector, k):
        #query using Asymmetric Distance Computation
        if self.index is None:
            raise RuntimeError("Index has not been built. Call fit() first.")
            
        # finding probe clusters using IVF
        query_vector_reshaped = query_vector.reshape(1, -1)
        distances_to_centroids = self.ivf.kmeans.transform(query_vector_reshaped)[0]
        probe_indices = np.argsort(distances_to_centroids)[:self.ivf.n_probes]
        
        candidate_indices = []
        for cluster_idx in probe_indices:
            candidate_indices.extend(self.ivf.inverted_index[cluster_idx])
            
        if not candidate_indices:
            return [], []
            
        # Asymmetric Distance Computation (ADC)
        # precomputing distance table for the query vector
        dist_table = np.empty((self.m_subspaces, self.k_centroids_pq), dtype=np.float32)
        for m in range(self.m_subspaces):
            query_sub_vec = query_vector[m*self.d_sub:(m+1)*self.d_sub]
            dist_table[m, :] = np.linalg.norm(self.pq_codebooks[m] - query_sub_vec, axis=1)**2

        # approximate distances for all candidates
        approx_distances_sq = np.zeros(len(candidate_indices), dtype=np.float32)
        candidate_pq_codes = self.pq_codes[candidate_indices]
        for i in range(len(candidate_indices)):
            for m in range(self.m_subspaces):
                approx_distances_sq[i] += dist_table[m, candidate_pq_codes[i, m]]
        
        approx_distances = np.sqrt(approx_distances_sq)
        
        # getting top k based on approximate distances
        num_results = min(k, len(candidate_indices))
        top_k_indices_local = np.argsort(approx_distances)[:num_results]

        # Re-ranking with ADC results
        neighbor_indices = np.array(candidate_indices)[top_k_indices_local]
        neighbor_ids = self.ids[neighbor_indices].tolist()
        neighbor_distances = approx_distances[top_k_indices_local].tolist()

        return neighbor_ids, neighbor_distances