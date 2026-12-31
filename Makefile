CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -lsfml-graphics -lsfml-window -lsfml-system

SRC = main.cpp Engine.cpp Matrices.cpp Particle.cpp
OBJ = $(SRC:.cpp=.o)
DEP = $(OBJ:.o=.d)
TARGET = program
TEST_TARGET = matrix_tests
PARTICLE_TEST_TARGET = particle_timestep_tests
RENDER_TEST_TARGET = particle_render_tests
ALLOCATION_TEST_TARGET = particle_allocation_tests

.PHONY: all check check-render clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TEST_TARGET): tests/matrix_tests.cpp Matrices.cpp Matrices.h
	$(CXX) $(CXXFLAGS) -I. tests/matrix_tests.cpp Matrices.cpp -o $(TEST_TARGET)

$(PARTICLE_TEST_TARGET): tests/particle_timestep.cpp Particle.cpp Matrices.cpp Particle.h Matrices.h ParticleSimulation.h ParticleCoordinates.h ParticleRandom.h
	$(CXX) $(CXXFLAGS) -I. tests/particle_timestep.cpp Particle.cpp Matrices.cpp -o $@ $(LDFLAGS)

$(ALLOCATION_TEST_TARGET): tests/particle_allocation.cpp tests/allocation_counter.cpp Particle.cpp Matrices.cpp Particle.h Matrices.h ParticleCoordinates.h ParticleRandom.h
	$(CXX) $(CXXFLAGS) -I. tests/particle_allocation.cpp tests/allocation_counter.cpp Particle.cpp Matrices.cpp -o $@ $(LDFLAGS)

check: $(TEST_TARGET) $(PARTICLE_TEST_TARGET) $(ALLOCATION_TEST_TARGET)
	./$(TEST_TARGET)
	./$(PARTICLE_TEST_TARGET)
	./$(ALLOCATION_TEST_TARGET)

$(RENDER_TEST_TARGET): tests/particle_render.cpp Particle.cpp Matrices.cpp Particle.h Matrices.h ParticleCoordinates.h ParticleRandom.h ParticleSimulation.h
	$(CXX) $(CXXFLAGS) -I. tests/particle_render.cpp Particle.cpp Matrices.cpp -o $@ $(LDFLAGS)

check-render: $(RENDER_TEST_TARGET)
	./$(RENDER_TEST_TARGET)

clean:
	rm -f $(OBJ) $(DEP) $(TARGET) $(TEST_TARGET) $(PARTICLE_TEST_TARGET) $(RENDER_TEST_TARGET) $(ALLOCATION_TEST_TARGET)

-include $(DEP)
