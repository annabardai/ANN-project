import struct
import math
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

def siftread(file_path: str) -> SIFTData:
    sift = SIFTData()
    
    try:
        with open(file_path, 'rb') as input_file:
            # Get file size to determine number of vectors
            input_file.seek(0, 2)  # Seek to end
            file_size = input_file.tell()  # Fixed: use tell() instead of tellg()
            input_file.seek(0, 0)  # Seek back to beginning
            
            # Each SIFT vector: 4 bytes (dimension) + 128 * 4 bytes (coordinates) = 516 bytes
            sift.no_of_vectors = file_size // 516
            
            if sift.no_of_vectors == 0:
                print("File is too small or empty")
                return SIFTData()
            
            # Initialize vectors
            sift.initialize_vectors()
            
            # Read each vector
            for j in range(sift.no_of_vectors):
                # Read dimension (4 bytes, little-endian int32)
                dim_bytes = input_file.read(4)
                if not dim_bytes or len(dim_bytes) != 4:
                    break
                
                sift.dimension = struct.unpack('<i', dim_bytes)[0]
                
                # Read 128 float coordinates
                for _ in range(128):
                    float_bytes = input_file.read(4)
                    if not float_bytes or len(float_bytes) != 4:
                        break
                    
                    coordinate = struct.unpack('<f', float_bytes)[0]
                    sift.add_coordinate(j, coordinate)
                
                # Normalize the vector to unit length
                magnitude = 0.0
                for coord in sift.vectors[j]:
                    magnitude += coord * coord
                magnitude = math.sqrt(magnitude)
                
                if magnitude > 0:
                    for k in range(len(sift.vectors[j])):
                        sift.vectors[j][k] /= magnitude
                        
    except IOError:
        print("Unable to open file")
        return SIFTData()
    
    return sift


# Alternative version that closely mimics the original C++ byte-by-byte reading
def siftread_original_style(file_path: str) -> SIFTData:
    sift = SIFTData()
    
    try:
        with open(file_path, 'rb') as input_file:
            # Get file size to determine number of vectors
            input_file.seek(0, 2)
            file_size = input_file.tell()  # Fixed: use tell() instead of tellg()
            input_file.seek(0, 0)
            sift.no_of_vectors = file_size // 516
            
            if sift.no_of_vectors == 0:
                print("File is too small or empty")
                return SIFTData()
            
            offset = 0
            i = 0  # counts values inside a vector (0 = dimension, 1-128 = floats)
            j = 0  # which vector we are filling
            buffer = [0] * 4
            initialized_vectors = False
            
            while True:
                byte = input_file.read(1)
                if not byte:
                    break
                    
                offset += 1
                
                # Store byte in buffer
                buffer[(offset - 1) % 4] = byte[0]
                
                # Every 4 bytes -> we can form one number
                if offset % 4 == 0:
                    # Little endian int
                    int_value = (buffer[0]) | \
                                (buffer[1] << 8) | \
                                (buffer[2] << 16) | \
                                (buffer[3] << 24)
                    
                    # First value of each vector is the dimension
                    if i == 0:
                        sift.dimension = int_value
                        i += 1
                        continue
                    
                    # After reading first dimension -> alloc memory once
                    if not initialized_vectors:
                        sift.initialize_vectors()
                        initialized_vectors = True
                    
                    # Interpret same 4 bytes as float
                    # Convert int bits to float using struct pack/unpack
                    float_bytes = struct.pack('<I', int_value & 0xFFFFFFFF)
                    float_value = struct.unpack('<f', float_bytes)[0]
                    
                    sift.add_coordinate(j, float_value)
                    i += 1
                    
                    # When we reach 1 int + 128 floats -> next vector
                    if i == 129:
                        # Normalize the vector to unit length
                        magnitude = 0.0
                        for coord in sift.vectors[j]:
                            magnitude += coord * coord
                        magnitude = math.sqrt(magnitude)
                        
                        if magnitude > 0:
                            for k in range(len(sift.vectors[j])):
                                sift.vectors[j][k] /= magnitude
                        
                        i = 0  # reset index inside vector
                        j += 1  # move to next vector
    
    except IOError:
        print("Unable to open file")
        return SIFTData()
    
    return sift