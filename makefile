CXX = g++
CXXFLAGS = -std=c++17 -Wall -O3

# Source files
SOURCES = main.cpp distance.cpp utils.cpp SIFTreader.cpp mnist_read.cpp search.cpp lsh_utils.cpp
OBJECTS = $(SOURCES:.cpp=.o)

# Grid search source files
GRID_SOURCES = grid_search_lsh.cpp distance.cpp utils.cpp SIFTreader.cpp mnist_read.cpp search.cpp lsh_utils.cpp
GRID_OBJECTS = $(GRID_SOURCES:.cpp=.o)

# Hypercube grid search source files
GRID_HYPERCUBE_SOURCES = grid_search_hypercube.cpp distance.cpp utils.cpp SIFTreader.cpp mnist_read.cpp search.cpp lsh_utils.cpp
GRID_HYPERCUBE_OBJECTS = $(GRID_HYPERCUBE_SOURCES:.cpp=.o)

# Executables
EXEC = search
GRID_EXEC = grid_search_lsh
GRID_HYPERCUBE_EXEC = grid_search_hypercube

# Build
all: $(EXEC) $(GRID_EXEC) $(GRID_HYPERCUBE_EXEC)
	@echo "Build complete! Usage:"
	@echo "  ./search -d <input> -q <query> -o <output> -type mnist -lsh -N 10"
	@echo "  ./search -d <input> -q <query> -kproj <int> -w <double> -M <int> -probes <int> -o <output> -N <int> -R <radius> -type <flag> -range <true|false> -hypercube"
	@echo "  ./search -d <input> -q <query> -kclusters <int> -nprobe <int> -o <output> -N <int> -R <radius> -type <flag> -range <true|false> -ivfflat -seed <int>"
	@echo "  ./search -d <input> -q <query> -kclusters <int> -nprobe <int> -M <int> -nbits <int> -o <output> -N <int> -R <radius> -type <flag> -range <true|false> -ivfpq -seed <int>"
	@echo "  ./grid_search_lsh -type mnist -d <train> -q <test> -o <output.csv> -N 1 -nq 100"
	@echo "  ./grid_search_hypercube -type mnist -d <train> -q <test> -o <output.csv> -N 1 -nq 100"

$(EXEC): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS)

$(GRID_EXEC): $(GRID_OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(GRID_OBJECTS)

$(GRID_HYPERCUBE_EXEC): $(GRID_HYPERCUBE_OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(GRID_HYPERCUBE_OBJECTS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

# Clean
clean:
	rm -f $(OBJECTS) $(GRID_OBJECTS) $(GRID_HYPERCUBE_OBJECTS) $(EXEC) $(GRID_EXEC) $(GRID_HYPERCUBE_EXEC)

# Test targets
# LSH tests
test_mnist_lsh: $(EXEC)
	./$(EXEC) -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
<<<<<<< HEAD
	          -o output_mnist_lsh.txt -type mnist -lsh -k 2 -L 10 -N 1 -R 2000 -w 1024 -max_queries 1000 -max_train 10000

test_sift_lsh: $(EXEC)
	./$(EXEC) -d sift_base.fvecs -q sift_query.fvecs \
	          -o output_sift_lsh.txt -type sift -lsh -k 2 -L 10 -N 1 -R 2.0 -w 4 -max_queries 100 -max_train 100
=======
	          -o output_mnist_lsh.txt -type mnist -lsh -k 4 -L 5 -N 1 -R 2000 -w 40

test_sift_lsh: $(EXEC)
	./$(EXEC) -d sift_base.fvecs -q sift_query.fvecs \
	          -o output_sift_lsh.txt -type sift -lsh -k 4 -L 5 -N 1 -R 2.0 -w 4
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981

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

# IVFPQ tests (with default parameters: seed=1, kclusters=50, nprobe=5, M=16, nbits=8, N=1, R=2000 for MNIST, R=2 for SIFT)
test_mnist_ivfpq: $(EXEC)
	./$(EXEC) -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
	          -o output_mnist_ivfpq.txt -type mnist -ivfpq \
	          -seed 1 -kclusters 50 -nprobe 5 -M 16 -nbits 8 -N 1 -R 2000

test_sift_ivfpq: $(EXEC)
	./$(EXEC) -d sift_base.fvecs -q sift_query.fvecs \
	          -o output_sift_ivfpq.txt -type sift -ivfpq \
	          -seed 1 -kclusters 50 -nprobe 5 -M 16 -nbits 8 -N 1 -R 2.0

# Grid search tests
grid_mnist: $(GRID_EXEC)
	./$(GRID_EXEC) -type mnist -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
	               -o grid_search_mnist.csv -N 1 -nq 100

grid_sift: $(GRID_EXEC)
	./$(GRID_EXEC) -type sift -d sift_base.fvecs -q sift_query.fvecs \
	               -o grid_search_sift.csv -N 1 -nq 100

# Hypercube grid search tests
grid_hypercube_mnist: $(GRID_HYPERCUBE_EXEC)
	./$(GRID_HYPERCUBE_EXEC) -type mnist -d train-images.idx3-ubyte -q t10k-images.idx3-ubyte \
	                         -o grid_search_hypercube_mnist.csv -N 1 -nq 100

grid_hypercube_sift: $(GRID_HYPERCUBE_EXEC)
	./$(GRID_HYPERCUBE_EXEC) -type sift -d sift_base.fvecs -q sift_query.fvecs \
	                         -o grid_search_hypercube_sift.csv -N 1 -nq 100

# Backward compatibility aliases
test_mnist: test_mnist_lsh
test_sift: test_sift_lsh

<<<<<<< HEAD
.PHONY: all clean test_mnist_lsh test_sift_lsh test_mnist_hypercube test_sift_hypercube test_mnist_ivfflat test_sift_ivfflat test_mnist_ivfpq test_sift_ivfpq test_mnist test_sift grid_mnist grid_sift grid_hypercube_mnist grid_hypercube_sift
=======
.PHONY: all clean test_mnist_lsh test_sift_lsh test_mnist_hypercube test_sift_hypercube test_mnist_ivfflat test_sift_ivfflat test_mnist_ivfpq test_sift_ivfpq test_mnist test_sift grid_mnist grid_sift grid_hypercube_mnist grid_hypercube_sift
>>>>>>> 7773780232ef4b42c5e99456e861f37fd5a8d981
