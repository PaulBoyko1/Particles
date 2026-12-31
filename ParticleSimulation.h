#pragma once

#include "Particle.h"
#include "ParticleRandom.h"
#include <algorithm>
#include <cstddef>
#include <vector>

// Advance live particles and remove those that have reached the end of their
// lifetime before the next draw, while preserving the order of survivors.
inline void advanceParticles(std::vector<Particle>& particles, float dt, bool paused = false) {
    if (paused) return;
    for (auto& particle : particles) {
        if (particle.getTTL() > 0.0f) particle.update(dt);
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
        [](const Particle& p) { return p.getTTL() <= 0.0f; }), particles.end());
}

inline constexpr std::size_t maxLiveParticles = 2000;
inline constexpr std::size_t particlesPerBurst = 5;

// Preserve existing particles when full. A burst may be partial near capacity.
inline std::size_t spawnParticleBurst(std::vector<Particle>& particles,
                                      sf::RenderTarget& target, sf::Vector2i position,
                                      std::size_t limit = maxLiveParticles) {
    if (particles.size() >= limit) return 0;
    const auto count = std::min(particlesPerBurst, limit - particles.size());
    for (std::size_t i = 0; i < count; ++i) {
        const int points = particleRandom().below(26) + 25;
        particles.emplace_back(target, points, position);
    }
    return count;
}

// The elapsed interval belongs to particles and pause state that existed
// before polling the next frame's input. Newly spawned particles must not
// age for time that passed before their click.
template <typename PollInput>
inline void advanceSceneFrame(std::vector<Particle>& particles, float elapsed,
                              bool wasPaused, PollInput pollInput) {
    advanceParticles(particles, elapsed, wasPaused);
    pollInput();
}

inline void buildVisibleScene(const std::vector<Particle>& particles,
                              const sf::FloatRect& bounds,
                              std::vector<sf::Vertex>& vertices) {
    vertices.clear();
    for (const auto& particle : particles)
        if (particle.intersects(bounds)) particle.appendTriangles(vertices);
}
