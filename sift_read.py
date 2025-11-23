import struct
import math
import numpy as np
from typing import List

class SIFTData:
    def __init__(self):
        self.dimension = 0
        self.no_of_vectors = 0
        self.vectors = []
    
    def initialize_vectors(self):
        self.vectors = [[] for _ in range(self.no_of_vectors)]
    
    def add_coordinate(self, j: int, coordinate: float):
        self.vectors[j].append(coordinate)

def siftread(file_path: str, vector_output: str) -> SIFTData:
    sift = SIFTData()
    
    try:
        with open(file_path, 'rb') as input_file:
            input_file.seek(0, 2)  # Seek to end
            file_size = input_file.tell()
            input_file.seek(0, 0)
            sift.no_of_vectors = file_size // 516
            
            if sift.no_of_vectors == 0:
                print("File is too small or empty")
                return SIFTData()
            
            sift.initialize_vectors()
            
            for j in range(sift.no_of_vectors):
                dim_bytes = input_file.read(4)
                if not dim_bytes or len(dim_bytes) != 4:
                    break
                sift.dimension = struct.unpack('<i', dim_bytes)[0]
                for _ in range(128):
                    float_bytes = input_file.read(4)
                    if not float_bytes or len(float_bytes) != 4:
                        break
                    coordinate = struct.unpack('<f', float_bytes)[0]
                    sift.add_coordinate(j, coordinate)
                # Normalize the vector to unit length
                magnitude = math.sqrt(sum(coord * coord for coord in sift.vectors[j]))
                if magnitude > 0:
                    for k in range(len(sift.vectors[j])):
                        sift.vectors[j][k] /= magnitude
    except IOError:
        print("Unable to open file")
        return SIFTData()
    
    X = np.array(sift.vectors, dtype=np.float32)
    np.save(vector_output + ".npy", X)
    return sift