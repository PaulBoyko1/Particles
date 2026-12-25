#pragma once

#include "Particle.h"
#include <algorithm>
#include <vector>

// Advance live particles and remove those that have reached the end of their
// lifetime before the next draw, while preserving the order of survivors.
inline void advanceParticles(std::vector<Particle>& particles, float dt) {
    for (auto& particle : particles) {
        if (particle.getTTL() > 0.0f) particle.update(dt);
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
        [](const Particle& p) { return p.getTTL() <= 0.0f; }), particles.end());
}
