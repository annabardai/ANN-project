import numpy as np
import heapq
from typing import List, Tuple
import time
from sklearn.neighbors import NearestNeighbors
import numpy as np
from sklearn.neighbors import NearestNeighbors

class KNNGraph:
    def __init__(self, k: int = 10):
        self.k = k
        self.graph = {}  # node_id -> list of (neighbor_id, distance)
    
    def build(self, data: np.ndarray):
        """
        Build kNN graph using scikit-learn's efficient NearestNeighbors.
        data: np.ndarray of shape (n_samples, n_features)
        """
        print(f"Building kNN graph with k={self.k} for {len(data)} points using scikit-learn...")
        nbrs = NearestNeighbors(n_neighbors=self.k+1, algorithm='auto', metric='euclidean')
        nbrs.fit(data)
        # For each point, get its k+1 nearest neighbors (includes itself)
        distances, indices = nbrs.kneighbors(data)  # shapes: (n_samples, k+1)
        
        self.graph = {}
        for idx, (neighbors, dists) in enumerate(zip(indices, distances)):
            # Exclude self (distance=0, index == idx)
            filtered = [(nid, dist) for nid, dist in zip(neighbors, dists) if nid != idx]
            # Only keep top k
            self.graph[idx] = filtered[:self.k]

        print("kNN graph construction completed.")
    
    def get_neighbors(self, node_id: int):
        """Get k nearest neighbors for a node"""
        return self.graph.get(node_id, [])

    def save_to_file(self, filename: str):
        """Save kNN graph to file"""
        with open(filename, 'w') as f:
            f.write(f"{self.k}\n")
            for node_id, neighbors in self.graph.items():
                neighbor_str = " ".join(f"{nid}:{dist:.6f}" for nid, dist in neighbors)
                f.write(f"{node_id} {neighbor_str}\n")
        print(f"kNN graph saved to {filename}")

    def load_from_file(self, filename: str):
        """Load kNN graph from file"""
        self.graph = {}
        with open(filename, 'r') as f:
            self.k = int(f.readline().strip())
            for line in f:
                parts = line.strip().split()
                node_id = int(parts[0])
                neighbors = []
                for neighbor_str in parts[1:]:
                    nid, dist = neighbor_str.split(':')
                    neighbors.append((int(nid), float(dist)))
                self.graph[node_id] = neighbors
        print(f"kNN graph loaded from {filename}")

# Example usage:
# data = ... # np.ndarray, shape (num_points, num_features)
# knn = KNNGraphFast(k=10)
# knn.build(data)