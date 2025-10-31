CXX = g++
CXXFLAGS = -std=c++17 -Wall -O3

# Source files
SOURCES = main.cpp distance.cpp utils.cpp SIFTreader.cpp mnist_read.cpp search.cpp lsh_utils.cpp
OBJECTS = $(SOURCES:.cpp=.o)


# Executables
EXEC = search

# Build
all: $(EXEC) $(GRID_EXEC) $(GRID_HYPERCUBE_EXEC)
	@echo "Build complete! Usage:"
	@echo "  ./search -d <input> -q <query> -o <output> -type mnist -lsh -N 10"
	@echo "  ./search -d <input> -q <query> -kproj <int> -w <double> -M <int> -probes <int> -o <output> -N <int> -R <radius> -type <flag> -range <true|false> -hypercube"
	@echo "  ./search -d <input> -q <query> -kclusters <int> -nprobe <int> -o <output> -N <int> -R <radius> -type <flag> -range <true|false> -ivfflat -seed <int>"
	@echo "  ./search -d <input> -q <query> -kclusters <int> -nprobe <int> -M <int> -nbits <int> -o <output> -N <int> -R <radius> -type <flag> -range <true|false> -ivfpq -seed <int>"

$(EXEC): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

# Clean
clean:
	rm -f $(OBJECTS) $(GRID_OBJECTS) $(GRID_HYPERCUBE_OBJECTS) $(DIAGNOSE_OBJECTS) $(DIAGNOSE_SIFT_OBJECTS) $(EXEC) $(GRID_EXEC) $(GRID_HYPERCUBE_EXEC) $(DIAGNOSE_EXEC) $(DIAGNOSE_SIFT_EXEC)


# LSH tests
test_mnist_lsh: $(EXEC)
	./$(EXEC) -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
	          -o output_mnist_lsh.txt -type mnist -lsh -k 2 -L 10 -N 1 -R 2000 -w 1000

test_sift_lsh: $(EXEC)
	./$(EXEC) -d sift_base.fvecs -q sift_query.fvecs \
	          -o output_sift_lsh.txt -type sift -lsh -k 2 -L 5 -N 1 -R 2.0 -w 4

# Hypercube tests (with default parameters: seed=1, kproj=14, w=4.0, M=10, probes=2, N=1)
test_mnist_hypercube: $(EXEC)
	./$(EXEC) -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
	          -o output_mnist_hypercube.txt -type mnist -hypercube \
	          -seed 1 -kproj 14 -w 1000 -M 1000 -probes 400 -N 1 -R 2000

test_sift_hypercube: $(EXEC)
	./$(EXEC) -d sift_base.fvecs -q sift_query.fvecs \
	          -o output_sift_hypercube.txt -type sift -hypercube \
	          -seed 1 -kproj 14 -w 4.0 -M 10 -probes 2 -N 1000 -R 2.0

# IVFFlat tests (with default parameters: seed=1, kclusters=50, nprobe=5, N=1, R=2000 for MNIST, R=2 for SIFT)
test_mnist_ivfflat: $(EXEC)
	./$(EXEC) -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
	          -o output_mnist_ivfflat.txt -type mnist -ivfflat \
	          -seed 1 -kclusters 50 -nprobe 5 -N 1 -R 2000

test_sift_ivfflat: $(EXEC)
	./$(EXEC) -d sift_base.fvecs -q sift_query.fvecs \
	          -o output_sift_ivfflat.txt -type sift -ivfflat \
	          -seed 1 -kclusters 50 -nprobe 5 -N 1 -R 2.0

test_mnist_ivfpq: $(EXEC)
	./$(EXEC) -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
	          -o output_mnist_ivfpq.txt -type mnist -ivfpq \
	          -seed 1 -kclusters 50 -nprobe 5 -M 16 -nbits 8 -N 1 -R 2000

test_sift_ivfpq: $(EXEC)
	./$(EXEC) -d sift_base.fvecs -q sift_query.fvecs \
	          -o output_sift_ivfpq.txt -type sift -ivfpq \
	          -seed 1 -kclusters 50 -nprobe 5 -M 16 -nbits 8 -N 1 -R 2.0

.PHONY: all clean test_mnist_lsh test_sift_lsh test_mnist_hypercube test_sift_hypercube test_mnist_ivfflat test_sift_ivfflat test_mnist_ivfpq test_sift_ivfpq

