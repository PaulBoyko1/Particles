#pragma once
#include <SFML/Graphics.hpp>
#include <cstddef>
#include "Particle.h"
using namespace sf;
using namespace std;
class Engine
{
private:
  // A regular RenderWindow
  RenderWindow m_Window;
  //vector for Particles
  vector<Particle> m_particles;
  // Retain capacity between frames; all particles share one triangle draw.
  std::vector<sf::Vertex> m_drawVertices;
  bool m_paused = false;
  bool m_skipUpdate = false;
  // Private functions for internal use only
  void input();
  void update(float dtAsSeconds);
  void draw();
public:
  // The Engine constructor
  Engine();
  // Run will call all the private functions
  void run(std::size_t maxFrames = 0, std::size_t initialParticles = 0);
};
