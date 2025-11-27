import numpy as np
from scipy.sparse import lil_matrix, csr_matrix

def parse_neighbor(neighbor_raw):
    raw_id = neighbor_raw.split(':')[0]
    return int(raw_id)

def knn_file_to_mutual_adjacency_graph(filename: str, n_points: int):
    neighbors = {}
    with open(filename, 'r') as f:
        k = int(f.readline().strip())
        for line in f:
            parts = line.strip().split()        
            node_id = int(parts[0])
            # cast key and neighbor values as int
            neighbors[node_id] = [int(parse_neighbor(n)) for n in parts[1:]]
    max_node_id = 0
    with open("mnist_knn_k.txt", 'r') as f:
        k = int(f.readline().strip())
        for line in f:
            parts = line.strip().split()
            node_id = int(parts[0])
            max_node_id = max(max_node_id, node_id)
            for neighbor in parts[1:]:
                neighbor_id = int(neighbor.split(":")[0])
                max_node_id = max(max_node_id, neighbor_id)
    adj = lil_matrix((n_points, n_points), dtype=np.int8)
    edges = 0
    for i in neighbors:
        for j in neighbors[i]:
            adj[i, j] = 1
            edges += 1 #counting graph edges
    
    mutuals = 0
    for i in range(n_points):
        for j in neighbors.get(i, []):
            if i in neighbors.get(j, []):
                adj[int(i), int(j)] = 2
                adj[int(i), int(j)] = 2
                mutuals += 1 #counting mutual edges

    return adj.tocsr()

def save_sparse_adjacency_to_txt(sparse_matrix: csr_matrix, filename: str):
    rows, cols = sparse_matrix.nonzero()
    # Flatten values so they are all scalars
    values = sparse_matrix[rows, cols].A1  # .A1 returns 1D array of values
    with open(filename, 'w') as f:
        for i, j, v in zip(rows, cols, values):
            f.write(f"{i} {j} {int(v)}\n")
            
def get_max_node_id(filename: str) -> int: #scans a kNN neighbors file and returns the maximum node/neighbor id found, plus one for matrix size.
    max_id = 0
    with open(filename, 'r') as f:
        k = int(f.readline().strip())  # skip the first line with k
        for line in f:
            parts = line.strip().split()
            node_id = int(parts[0])
            max_id = max(max_id, node_id)
            for neighbor in parts[1:]:
                neighbor_id = int(neighbor.split(":")[0])
                max_id = max(max_id, neighbor_id)
    return max_id + 1  # +1 so the matrix covers all the ids