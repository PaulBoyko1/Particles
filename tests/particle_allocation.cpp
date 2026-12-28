#include "Particle.h"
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
    std::srand(123);
    std::vector<Particle> particles;
    for (int i = 0; i < 100; ++i)
        particles.emplace_back(target, 50, sf::Vector2i(420 + i, 730 - i));
    allocations = 0;
    for (int n = 0; n < 60; ++n)
        for (auto& p : particles) p.update(0.016f);
    const auto count = allocations;
    std::cout << "Allocation count during 6000 particle updates: " << count << '\n';
    if (count != 0) throw std::runtime_error("particle update allocated memory");
}
