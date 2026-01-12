import numpy as np
import torch
import torch.nn.functional as F
import os
from .base import ANN
from nlsh_utils.knn_graph import KNNGraph
from nlsh_utils.knn_graph_adjacency import knn_file_to_mutual_adjacency_graph, save_sparse_adjacency_to_txt
from nlsh_utils.kahip_transform import adjacency_to_kahip_graph, run_kahip
from nlsh_utils.train_kahip_classifier import train_classifier

class NeuralLSH(ANN):
    def __init__(self, vectors, ids,
                 # Build-time parameters
                 knn=20, num_partitions=100,
                 # Search-time parameters
                 probes=5,
                 # Classifier parameters
                 hidden_dim=64, num_layers=3, epochs=10,
                 # Path to KaHIP executable ---
                 kahip_path: str = "./KaHIP/build/kaffpa"):
        
        super().__init__("Neural LSH", vectors, ids)
        self.device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
        
        # hyperparameters
        self.knn = knn
        self.num_partitions = num_partitions
        self.probes = probes
        self.hidden_dim = hidden_dim
        self.num_layers = num_layers
        self.epochs = epochs
        self.kahip_path = kahip_path 

        # index data structures
        self.model = None
        self.inverted_index = None

    def fit(self):
        print("\n--- Starting 'Real' Neural LSH Build Process ---")
        os.makedirs("nlsh_tmp", exist_ok=True)
        
        #building k-NN graph
        knn_graph_path = "nlsh_tmp/protein_knn.txt"
        knn_graph = KNNGraph(k=self.knn)
        knn_graph.build(self.vectors)
        knn_graph.save_to_file(knn_graph_path)

        #building Mutual Adjacency Graph
        adj_matrix = knn_file_to_mutual_adjacency_graph(knn_graph_path, len(self.vectors))
        adj_path = "nlsh_tmp/protein_adj.txt"
        save_sparse_adjacency_to_txt(adj_matrix, adj_path)
        
        #converting to KaHIP format
        kahip_graph_path = "nlsh_tmp/protein.graph"
        adjacency_to_kahip_graph(adj_path, kahip_graph_path, len(self.vectors))
        
        #run KaHIP for partitioning
        partition_file = run_kahip(kahip_graph_path, self.num_partitions, kahip_bin=self.kahip_path)
        labels = np.loadtxt(partition_file, dtype=int)
        
        #trains the Classifier
        self.model = train_classifier(
            self.vectors, labels, self.num_partitions,
            epochs=self.epochs, hidden_dim=self.hidden_dim, num_layers=self.num_layers
        ).to(self.device)
        self.model.eval()

        #builds the Inverted Index
        print("Building inverted index...")
        self.inverted_index = [[] for _ in range(self.num_partitions)]
        for vec_idx, label in enumerate(labels):
            self.inverted_index[label].append(vec_idx)
        
        self.index = {
            'model': self.model,
            'inverted_index': self.inverted_index
        }
        print("--- Neural LSH Build Complete ---")

    def query(self, query_vector, k):
        if self.index is None:
            raise RuntimeError("Index has not been built. Call fit() first.")
        
        query_tensor = torch.from_numpy(query_vector).unsqueeze(0).to(self.device)
        with torch.no_grad():
            logits = self.model(query_tensor)
            probs = F.softmax(logits, dim=1).cpu().numpy().squeeze()
        
        top_bins = np.argsort(probs)[-self.probes:][::-1]
        
        candidate_indices = []
        for bin_idx in top_bins:
            candidate_indices.extend(self.inverted_index[bin_idx])
        
        if not candidate_indices:
            return [], []
        
        candidate_indices = list(set(candidate_indices))
        
        candidate_vectors = self.vectors[candidate_indices]
        distances = np.linalg.norm(candidate_vectors - query_vector, axis=1)
        
        num_results = min(k, len(candidate_indices))
        top_k_indices_local = np.argsort(distances)[:num_results]
        
        neighbor_indices = np.array(candidate_indices)[top_k_indices_local]
        neighbor_ids = self.ids[neighbor_indices].tolist()
        neighbor_distances = distances[top_k_indices_local].tolist()
        
        return neighbor_ids, neighbor_distances