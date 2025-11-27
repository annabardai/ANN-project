import struct
import math
import numpy as np
from typing import List

class SIFTData:
    def __init__(self): #constructor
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
        with open(file_path, 'rb') as input_file: #read as binary
            input_file.seek(0, 2)  #seek to end of file
            file_size = input_file.tell()
            input_file.seek(0, 0)
            sift.no_of_vectors = file_size // 516
            
            if sift.no_of_vectors == 0:
                print("file read error") #empty file
                return SIFTData()
            
            sift.initialize_vectors()
            
            for j in range(sift.no_of_vectors):
                dimension_bytes = input_file.read(4)
                if not dimension_bytes or len(dimension_bytes) != 4:
                    break
                sift.dimension = struct.unpack('<i', dimension_bytes)[0]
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
        print("file could not be opened")
        return SIFTData()
    
    npvectors = np.array(sift.vectors, dtype=np.float32)
    np.save(vector_output + ".npy", npvectors)
    return sift