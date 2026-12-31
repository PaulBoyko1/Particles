#pragma once

#include <cstdint>
#include <random>
#include <stdexcept>

// Fixed engine and explicit mappings: the seed behaves identically across
// C library implementations, unlike rand() and distribution implementations.
class ParticleRandom {
public:
    explicit ParticleRandom(std::uint32_t seedValue = 1) : engine(seedValue) {}
    void seed(std::uint32_t value) { engine.seed(value); }
    std::uint32_t next() { return static_cast<std::uint32_t>(engine()); }

    std::uint32_t below(std::uint32_t bound) {
        if (bound == 0) throw std::invalid_argument("random bound must be positive");
        // Reject the short prefix so each residue is equally likely.
        const std::uint32_t threshold = (std::uint32_t{0} - bound) % bound;
        std::uint32_t value;
        do { value = next(); } while (value < threshold);
        return value % bound;
    }

    float unit() {
        return static_cast<float>(next() >> 8) / 16777216.0f;
    }

private:
    std::mt19937 engine;
};

inline ParticleRandom& particleRandom() {
    static ParticleRandom random;
    return random;
}
