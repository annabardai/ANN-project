from sift_read import siftread
from mnist_read import mnistread
import math
import struct


sift_path = "sift_base.fvecs"
mnist_path = "train-images.idx3-ubyte"

# Read SIFT data
sift_data = siftread(sift_path)
mnist_data = mnistread(mnist_path)

# Access SIFT data
print(f"SIFT Dimension: {sift_data.dimension}")
print(f"Number of vectors: {sift_data.no_of_vectors}")

if sift_data.vectors:
    print(f"First vector has {len(sift_data.vectors[0])} coordinates")
    print(f"First few coordinates: {sift_data.vectors[0][:5]}")
    
    # Verify normalization
    magnitude = sum(coord * coord for coord in sift_data.vectors[0])
    print(f"Magnitude of first vector (should be ~1.0): {math.sqrt(magnitude):.6f}")
else:
    print("No vectors loaded - file may not exist or be empty")
    
# Access MNIST data
print(f"MNIST Magic number: {mnist_data.magic_number}")
print(f"Number of items: {mnist_data.no_of_items}")
print(f"Image dimensions: {mnist_data.no_of_rows}x{mnist_data.no_of_columns}")

if mnist_data.images:
    print(f"First image has {len(mnist_data.images[0])} pixels")
    print(f"First few pixels of first image: {mnist_data.images[0][:10]}")
else:
    print("No images loaded - file may not exist or be empty")