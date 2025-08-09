# Compiler
CXX = g++

# Compiler Flags
CXXFLAGS = -std=c++11 -Wall

# Target Executable
TARGET = raytracer

# Source Files
SRC = parser.cpp ppm.cpp tinyxml2.cpp raytracer.cpp

# Header Files
HEADERS = parser.h ppm.h tinyxml2.h

# Object Files (replace .cpp with .o)
OBJ = $(SRC:.cpp=.o)

# Default Target
all: $(TARGET)

# Link object files to create the executable
$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJ)

# Compile each source file into an object file
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean up generated files
clean:
	rm -f $(OBJ) $(TARGET)

# Run the program
run: $(TARGET)
	./$(TARGET)

# Phony targets (non-file targets)
.PHONY: all clean run
