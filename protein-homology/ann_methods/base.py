import numpy as np
from sklearn.preprocessing import normalize

class ANN:
    def __init__(self, name, vectors, ids):
        if not isinstance(vectors, np.ndarray):
            raise TypeError("Vectors must be a numpy array.")
        if len(vectors) != len(ids):
            raise ValueError("Number of vectors and IDs must be the same.")
        
        self.name = name
        print(f"Normalizing vectors for {name} to use cosine distance.")
        self.vectors = normalize(vectors.astype(np.float32), axis=1)
        self.ids = np.array(ids)
        self.dimension = self.vectors.shape[1]
        self.index = None
        
    def fit(self):
        #builds the index for the search.
        raise NotImplementedError("Subclasses should implement this method.")

    def query(self, query_vector, k):
        #searches the index for the k nearest neighbors of the query_vector(which is L2-normalized)
        #returns (list, list),a tuple containing a list of neighbor IDs and a list of their distances.
        
        raise NotImplementedError("Subclasses should implement this method.")
