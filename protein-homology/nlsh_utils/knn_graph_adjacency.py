import numpy as np
from scipy.sparse import lil_matrix

def knn_file_to_mutual_adjacency_graph(filename: str, n_points: int):
    neighbors = {}
    with open(filename, 'r') as f:
        f.readline() #skip k
        for line in f:
            parts = line.strip().split()
            if not parts: continue
            node_id = int(parts[0])
            neighbors[node_id] = [int(n.split(':')[0]) for n in parts[1:]]

    adj = lil_matrix((n_points, n_points), dtype=np.int8)
    for i, j_list in neighbors.items():
        for j in j_list:
            if i < n_points and j < n_points:
                adj[i, j] = 1
    
    #using CSR matrix for row slicing to find mutual neighbors
    adj_csr = adj.tocsr()
    for i in range(n_points):
        #find where the reverse edge exists
        mutual_neighbors = [j for j in neighbors.get(i, []) if adj_csr[j, i] == 1]
        for j in mutual_neighbors:
             if i < n_points and j < n_points:
                adj[i, j] = 2 #mark as mutual
    
    return adj.tocsr()

def save_sparse_adjacency_to_txt(sparse_matrix, filename: str):
    with open(filename, 'w') as f:
        for i, j in zip(*sparse_matrix.nonzero()):
            v = sparse_matrix[i, j]
            f.write(f"{i} {j} {int(v)}\n")