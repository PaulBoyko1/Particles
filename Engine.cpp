#include "Engine.h"
#include "ParticleSimulation.h"
#include "ParticleCoordinates.h"
#include <cstdlib>
#include <ctime>

Engine::Engine() {
  VideoMode desktop = VideoMode::getDesktopMode();
  m_Window.create(desktop, "Click for particles!");
  m_Window.setView(particleView(m_Window.getSize()));
}
void Engine::run() {
  Clock clock;
  Time dt;
  float sec;

  cout << "Starting Particle unit tests..." << endl;
  Particle p(m_Window, 4, { (int)m_Window.getSize().x / 2, (int)m_Window.getSize().y / 2 });
  p.unitTests();
  cout << "Unit tests complete.  Starting engine..." << endl;
  while (m_Window.isOpen()) {
    dt = clock.restart();
    sec = dt.asSeconds();
    input();
    if (!m_Window.isOpen()) break;
    update(sec);
    draw();
  }
}
void Engine::input() {
  Event event;
  while (m_Window.pollEvent(event)) {
    if (event.type == Event::Closed ||
        (event.type == Event::KeyPressed && event.key.code == Keyboard::Escape)) {
      m_Window.close();
      return;
    }
    if (event.type == Event::Resized && event.size.width && event.size.height) {
      m_Window.setView(particleView({event.size.width, event.size.height}));
    }
    if (event.type == Event::MouseButtonPressed) {
      if (event.mouseButton.button == Mouse::Left) {
        for (int i = 0; i < 5; i++) {
          int r = (rand() % 26) + 25;
          Particle p(m_Window, r, Vector2i(event.mouseButton.x, event.mouseButton.y));
          m_particles.push_back(p);
        }
      }
    }
  }
}
void Engine::update(float dtAsSeconds) {
  advanceParticles(m_particles, dtAsSeconds);
}
void Engine::draw() {
  m_Window.clear();
  for (const auto& particle : m_particles)
  {
       m_Window.draw(particle);
  }
  m_Window.display();
}
