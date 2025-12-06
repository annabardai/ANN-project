import struct
from typing import List
import numpy as np

class MNISTData:
    def __init__(self):
        self.magic_number = 0
        self.no_of_items = 0
        self.no_of_rows = 0
        self.no_of_columns = 0
        self.images = []
    
    def initialize_images(self):
        self.images = [[] for _ in range(self.no_of_items)] # initialize empty lists for each image
    
    def add_pixel(self, j: int, pixel: int):
        self.images[j].append(pixel) # append one pixel value to image j

#--- Read MNIST image file manually ---
def mnistread(file_path: str, vector_output: str) -> MNISTData:
    mnist = MNISTData()
    
    try:
        with open(file_path, 'rb') as input_file: #read binary
            offset = 0
            i = 0  # pixel counter
            j = 0  # image index
            buffer = [0] * 4 #temporary buffer for header reading
            initialized_images = False
            
            while True:
                byte = input_file.read(1) #read one byte
                if not byte: #EOF
                    break
                    
                offset += 1
                
                # First 16 bytes
                if offset <= 16:
                    buffer[(offset - 1) % 4] = byte[0]
                    
                    # Every 4 bytes convert to integer
                    if offset % 4 == 0:
                        value = (buffer[0] << 24) | (buffer[1] << 16) | (buffer[2] << 8) | buffer[3]
                        
                        if offset == 4:
                            mnist.magic_number = value
                        elif offset == 8:
                            mnist.no_of_items = value
                        elif offset == 12:
                            mnist.no_of_rows = value
                        elif offset == 16:
                            mnist.no_of_columns = value
                    continue #continue to next byte
                
                #allocate memory for images after reading
                if not initialized_images:
                    mnist.initialize_images()
                    initialized_images = True
                
                mnist.add_pixel(j, byte[0])
                i += 1
                
                if i == 784:  # 28*28 pixels -> move to next image
                    i = 0
                    j += 1
                    
    except IOError:
        print("Unable to open file")
        return MNISTData()
    
    #normalize pixel values to [0,1] and save as .npy 
    npvectors = np.array([[px / 255.0 for px in img] for img in mnist.images], dtype=np.float32)   
    np.save(vector_output+ ".npy", npvectors)
    return mnist
