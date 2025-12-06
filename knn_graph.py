import numpy as np
import heapq
from typing import List, Tuple
import time
from sklearn.neighbors import NearestNeighbors
import numpy as np
from sklearn.neighbors import NearestNeighbors

class KNNGraph:
    def __init__(self, k: int = 10): #constructor
        self.k = k
        self.graph = {}  # node_id -> list of (neighbor_id, distance)
    
    def build(self, data: np.ndarray): #building knn graph
        #np.ndarray shape: (n_samples, n_features)
        
        print(f"building kNN graph with k={self.k} for {len(data)} points...")
        neighbors = NearestNeighbors(n_neighbors=self.k+1, algorithm='auto', metric='euclidean') # get the k+1 nearest neighbors of each point
        neighbors.fit(data)
        
        distances, indices = neighbors.kneighbors(data)  # shapes: (n_samples, k+1) k+1 because it includes the point itself
        
        self.graph = {}
        for idx, (neighbors, dists) in enumerate(zip(indices, distances)):
            # Exclude self (distance=0, index == idx)
            filtered = [(nid, dist) for nid, dist in zip(neighbors, dists) if nid != idx]           
            self.graph[idx] = filtered[:self.k] # only keep the first k points

        print("kNN graph construction completed.")
    
    def get_neighbors(self, node_id: int):
        return self.graph.get(node_id, []) #return the k nearest neighbors for a specific node

    def save_to_file(self, filename: str): #save knn graph in requested format
        with open(filename, 'w') as f:
            f.write(f"{self.k}\n")
            for node_id, neighbors in self.graph.items():
                neighbor_str = " ".join(f"{nid}:{dist:.6f}" for nid, dist in neighbors)
                f.write(f"{node_id} {neighbor_str}\n")
        print(f"kNN graph saved to {filename} file")

    def load_from_file(self, filename: str): #load graph
        self.graph = {}
        with open(filename, 'r') as f:
            self.k = int(f.readline().strip()) #first line has k
            for line in f:
                parts = line.strip().split()
                node_id = int(parts[0])
                neighbors = []
                for neighbor_str in parts[1:]:
                    nid, dist = neighbor_str.split(':')
                    neighbors.append((int(nid), float(dist)))
                self.graph[node_id] = neighbors
        print(f"kNN graph loaded from {filename}")

