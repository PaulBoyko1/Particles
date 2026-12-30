#include "Engine.h"
#include "ParticleSimulation.h"
#include "ParticleCoordinates.h"
#include <cstdlib>
#include <ctime>

Engine::Engine() {
  VideoMode desktop = VideoMode::getDesktopMode();
  m_Window.create(desktop, "Click for particles!");
  m_Window.setView(particleView(m_Window.getSize()));
  m_Window.setFramerateLimit(60);
  m_Window.setKeyRepeatEnabled(false);
}
void Engine::run(std::size_t maxFrames, std::size_t initialParticles) {

  cout << "Starting Particle unit tests..." << endl;
  Particle p(m_Window, 4, { (int)m_Window.getSize().x / 2, (int)m_Window.getSize().y / 2 });
  p.unitTests();
  cout << "Unit tests complete.  Starting engine..." << endl;
  if (initialParticles != 0) {
    // Spread deterministic startup bursts across the view, not one hotspot.
    const auto size = m_Window.getSize();
    const auto target = std::min(initialParticles, maxLiveParticles);
    for (std::size_t burst = 0; m_particles.size() < target; ++burst) {
      const sf::Vector2i position(
          static_cast<int>((burst % 8 + 1) * size.x / 9),
          static_cast<int>((burst / 8 % 6 + 1) * size.y / 7));
      spawnParticleBurst(m_particles, m_Window, position, target);
    }
    cout << "Initial particles: " << m_particles.size() << endl;
  }
  Clock frameClock;
  Clock elapsedClock;
  std::size_t renderedFrames = 0;
  std::size_t peakVertices = 0;
  while (m_Window.isOpen()) {
    const float sec = frameClock.restart().asSeconds();
    input();
    if (!m_Window.isOpen()) break;
    // A pause/resume event occurs after the clock sample; skip that transition interval.
    if (!m_skipUpdate) update(sec);
    m_skipUpdate = false;
    draw();
    if (maxFrames != 0) peakVertices = std::max(peakVertices, m_drawVertices.size());
    if (maxFrames != 0 && ++renderedFrames >= maxFrames) {
      cout << "Rendered " << renderedFrames << " frames in "
           << elapsedClock.getElapsedTime().asSeconds() << " seconds" << endl;
      cout << "Peak scene vertices: " << peakVertices << endl;
      m_Window.close();
    }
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
    if (event.type == Event::KeyPressed && event.key.code == Keyboard::Space) {
      m_paused = !m_paused;
      m_skipUpdate = true;
      cout << (m_paused ? "Simulation paused" : "Simulation resumed") << endl;
    }
    if (event.type == Event::KeyPressed && event.key.code == Keyboard::C) {
      cout << "Cleared " << m_particles.size() << " particles" << endl;
      m_particles.clear();
    }
    if (event.type == Event::Resized && event.size.width && event.size.height) {
      m_Window.setView(particleView({event.size.width, event.size.height}));
    }
    if (event.type == Event::MouseButtonPressed) {
      if (event.mouseButton.button == Mouse::Left) {
        spawnParticleBurst(m_particles, m_Window, {event.mouseButton.x, event.mouseButton.y});
      }
    }
  }
}
void Engine::update(float dtAsSeconds) {
  advanceParticles(m_particles, dtAsSeconds, m_paused);
}
void Engine::draw() {
  m_Window.clear();
  m_drawVertices.clear();
  for (const auto& particle : m_particles) {
    particle.appendTriangles(m_drawVertices);
  }
  if (!m_drawVertices.empty()) {
    m_Window.draw(m_drawVertices.data(), m_drawVertices.size(), sf::Triangles);
  }
  m_Window.display();
}
