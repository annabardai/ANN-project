import numpy as np
from scipy.sparse import lil_matrix, csr_matrix

def parse_neighbor(neighbor_raw):
    raw_id = neighbor_raw.split(':')[0]
    return int(raw_id)

def knn_file_to_mutual_adjacency(filename: str, n_points: int):
    neighbors = {}
    with open(filename, 'r') as f:
        k = int(f.readline().strip())
        for line in f:
            parts = line.strip().split()
            # FORCE Python int for key
            node_id = int(parts[0])
            # FORCE Python int for neighbor values
            neighbors[node_id] = [int(parse_neighbor(n)) for n in parts[1:]]
    print(f"Example neighbor keys: {list(neighbors.keys())[:10]}")
    print(f"Type of example key: {type(list(neighbors.keys())[0])}")
    # Debug: print first few neighbor lists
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
    print("Maximum node/neighbor id in file:", max_node_id)
    adj = lil_matrix((n_points, n_points), dtype=np.int8)
    edges = 0
    for i in neighbors:
        for j in neighbors[i]:
            adj[i, j] = 1
            edges += 1
    print(f"Added {edges} directed edges.")
    print(f"Final nonzero entries: {adj.nnz}")

    missing = [i for i in range(n_points) if int(i) not in neighbors]
    print(f"Missing nodes: {len(missing)}")
    print(f"Added {edges} directed edges.")
    mutuals = 0
    for i in range(n_points):
        for j in neighbors.get(i, []):
            if i in neighbors.get(j, []):
                adj[int(i), int(j)] = 2
                adj[int(i), int(j)] = 2
                mutuals += 1
    print(f"Marked {mutuals} edges as mutual.")
    print(f"Final nonzero entries: {adj.nnz}")

    return adj.tocsr()

def save_sparse_adjacency_to_txt(sparse_matrix: csr_matrix, filename: str):
    rows, cols = sparse_matrix.nonzero()
    # Flatten values so they are all scalars
    values = sparse_matrix[rows, cols].A1  # .A1 returns 1D array of values
    with open(filename, 'w') as f:
        for i, j, v in zip(rows, cols, values):
            f.write(f"{i} {j} {int(v)}\n")
            
def get_max_node_id(filename: str) -> int:
    """
    Scans a kNN neighbors file and returns the maximum node/neighbor id found, plus one for matrix size.
    """
    max_id = 0
    with open(filename, 'r') as f:
        k = int(f.readline().strip())  # Skip the first line with k
        for line in f:
            parts = line.strip().split()
            node_id = int(parts[0])
            max_id = max(max_id, node_id)
            for neighbor in parts[1:]:
                neighbor_id = int(neighbor.split(":")[0])
                max_id = max(max_id, neighbor_id)
    return max_id + 1  # +1 so matrix covers all ids