CXX = g++
CXXFLAGS = -Wall
TARGET = main
SOURCES = main.cpp mnist_read.cpp lsh.cpp

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES)

clean:
	rm -f $(TARGET)

.PHONY: clean