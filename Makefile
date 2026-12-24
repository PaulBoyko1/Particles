CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -lsfml-graphics -lsfml-window -lsfml-system

SRC = main.cpp Engine.cpp Matrices.cpp Particle.cpp
OBJ = $(SRC:.cpp=.o)
TARGET = program
TEST_TARGET = matrix_tests

.PHONY: all check clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

$(TEST_TARGET): tests/matrix_tests.cpp Matrices.cpp Matrices.h
	$(CXX) $(CXXFLAGS) -I. tests/matrix_tests.cpp Matrices.cpp -o $(TEST_TARGET)

check: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(OBJ) $(TARGET) $(TEST_TARGET)
