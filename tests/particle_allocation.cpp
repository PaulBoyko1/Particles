#include "Particle.h"
#include "ParticleRandom.h"
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

extern std::size_t allocations;
class Target : public sf::RenderTarget {
public:
    sf::Vector2u getSize() const override { return {1280, 1280}; }
};
int main() {
    Target target;
    particleRandom().seed(123);
    std::vector<Particle> particles;
    for (int i = 0; i < 100; ++i)
        particles.emplace_back(target, 50, sf::Vector2i(420 + i, 730 - i));
    allocations = 0;
    for (int n = 0; n < 60; ++n)
        for (auto& p : particles) p.update(0.016f);
    const auto count = allocations;
    std::cout << "Allocation count during 6000 particle updates: " << count << '\n';
    if (count != 0) throw std::runtime_error("particle update allocated memory");
    std::vector<sf::Vertex> vertices;
    for (const auto& p : particles) p.appendTriangles(vertices);
    if (vertices.size() != 15000) throw std::runtime_error("unexpected scene triangle count");
    allocations = 0;
    for (int n = 0; n < 60; ++n) {
        vertices.clear();
        for (const auto& p : particles) p.appendTriangles(vertices);
    }
    const auto stagingCount = allocations;
    std::cout << "Allocations to rebuild warmed scene geometry 60 times: " << stagingCount << '\n';
    if (stagingCount != 0) throw std::runtime_error("scene staging allocated after warmup");
}
