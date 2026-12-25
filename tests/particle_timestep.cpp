#include "Particle.h"
#include "ParticleSimulation.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
float distance(sf::Vector2f a, sf::Vector2f b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}
class FixedSizeTarget final : public sf::RenderTarget {
public:
    sf::Vector2u getSize() const override { return {1280, 1280}; }
};
int main(int argc, char**) {
    FixedSizeTarget target;
    std::srand(123);
    Particle coarse(target, 8, {640, 640});
    std::srand(123);
    Particle fine(target, 8, {640, 640});
    if (argc == 1) {
        const auto before = coarse.getVertexPosition(0);
        coarse.update(0);
        require(distance(before, coarse.getVertexPosition(0)) == 0, "zero step changed shape");
        coarse.update(-0.2f);
        coarse.update(std::numeric_limits<float>::infinity());
        coarse.update(std::numeric_limits<float>::quiet_NaN());
        require(coarse.getTTL() == TTL, "invalid steps changed lifetime");
        require(distance(coarse.getCenter(), fine.getCenter()) == 0, "invalid steps moved particle");
        require(distance(before, coarse.getVertexPosition(0)) == 0, "invalid steps changed shape");
    }
    coarse.update(0.5f);
    for (int n = 0; n < 30; ++n) fine.update(0.5f/30);
    require(distance(coarse.getCenter(), fine.getCenter()) < 0.001f, "position depends on frame rate");
    require(std::abs(coarse.getTTL() - fine.getTTL()) < 0.0001f, "lifetime depends on frame rate");
    for (int j = 0; j < 8; ++j)
        require(distance(coarse.getVertexPosition(j), fine.getVertexPosition(j)) < 0.001f, "shape depends on frame rate");
    coarse.update(10);
    require(coarse.getTTL() == 0, "lifetime not clamped to zero");
    const auto expired = coarse.getCenter();
    coarse.update(1);
    require(distance(coarse.getCenter(), expired) == 0, "expired particle moved");
    std::vector<Particle> particles;
    std::srand(42);
    for (int i = 0; i < 5; ++i) particles.emplace_back(target, 8, sf::Vector2i{640, 640});
    particles[0].update(4.5f);
    particles[1].update(3.0f);
    particles[2].update(5.0f);
    particles[3].update(4.5f);
    particles[4].update(1.0f);
    Particle expectedFirst = particles[1];
    Particle expectedSecond = particles[4];
    expectedFirst.update(0.5f);
    expectedSecond.update(0.5f);
    advanceParticles(particles, 0.5f);
    require(particles.size() == 2, "expired particles still present in draw list");
    require(particles[0].getTTL() == expectedFirst.getTTL() && particles[1].getTTL() == expectedSecond.getTTL(),
            "survivors reordered or incorrect lifetime");
    require(distance(particles[0].getCenter(), expectedFirst.getCenter()) == 0
            && distance(particles[1].getCenter(), expectedSecond.getCenter()) == 0, "survivor motion changed");
    advanceParticles(particles, 10.0f);
    require(particles.empty(), "all particles should expire");
    advanceParticles(particles, 1.0f);
    require(particles.empty(), "empty simulation update");
    std::cout << "Particle timestep regressions passed\n";
}
