import numpy as np
from scipy.sparse import lil_matrix, csr_matrix

def parse_neighbor(neighbor_raw):
    #Extracts only the neighbor ID from a 'ID:distance' string.
    raw_id = neighbor_raw.split(':')[0]
    return int(raw_id)

def knn_file_to_mutual_adjacency_graph(filename: str, n_points: int):
    
    #Reads a k-NN graph file and creates a sparse adjacency matrix where edges can be one sided (1), or mutual (2)

    neighbors = {}

    #--- read the k-NN graph file ---
    with open(filename, 'r') as f:
        
        try:
            k = int(f.readline().strip()) #first line has k
        except (IOError, ValueError):
            print(f"Warning: Could not read k from first line of {filename}")
            k = -1

        for line in f:
            parts = line.strip().split()
            if not parts:
                continue
            node_id = int(parts[0])
            # Create a list of neighbor IDs, ignoring distances
            neighbors[node_id] = [parse_neighbor(n) for n in parts[1:]]


    # Creates an adjacency matrix using the provided n_points for its size
    adj = lil_matrix((n_points, n_points), dtype=np.int8)
    
    # mark all directed edges from the k-NN graph
    for i in neighbors:
        for j in neighbors[i]:
            # ensure indices are within the bounds of the matrix
            if i < n_points and j < n_points:
                adj[i, j] = 1
    
    # checking for mutual neighbors and update the weight to 2
    for i in range(n_points):
        # using get() to handle nodes that might not have neighbors
        for j in neighbors.get(i, []):
            # checking if the reverse edge exists
            if j in neighbors and i in neighbors.get(j, []):
                # ensuring indices are within bounds before setting
                if i < n_points and j < n_points:
                    adj[i, j] = 2
                    

    # Convert to CSR format 
   
    neighbors[node_id] = [parse_neighbor(n) for n in parts[1:]]

    adj = lil_matrix((n_points, n_points), dtype=np.int8)
    
    for i in neighbors:
        for j in neighbors[i]:
            if i < n_points and j < n_points:
                adj[i, j] = 1
    
    for i in range(n_points):
        for j in neighbors.get(i, []):
            if j in neighbors and i in neighbors.get(j, []):
                if i < n_points and j < n_points:
                    adj[i, j] = 2
    
    return adj.tocsr()
                 
def save_sparse_adjacency_to_txt(sparse_matrix: csr_matrix, filename: str):
    #Saves the non-zero elements of a sparse matrix to a text file
    rows, cols = sparse_matrix.nonzero()
    # flattening values so they are all scalars
    values = sparse_matrix[rows, cols].A1  # .A1 returns 1D array of values
    with open(filename, 'w') as f:
       
        
        for i, j, v in zip(rows, cols, values):

            f.write(f"{i} {j} {int(v)}\n")
            
def get_max_node_id(filename: str) -> int:

    max_id = 0
    with open(filename, 'r') as f:
        try:
            # skip the first line with k
            f.readline()
        except (IOError, ValueError):
            pass

        for line in f:
            parts = line.strip().split()
            if not parts:
                continue
            node_id = int(parts[0])
            max_id = max(max_id, node_id)
            # checking neighbors
            for neighbor in parts[1:]:
                neighbor_id = parse_neighbor(neighbor)
                max_id = max(max_id, neighbor_id)
    return max_id + 1  # +1 -> number of nodes (e.g. 0..max_id)