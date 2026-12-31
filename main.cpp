#include "Engine.h"
#include "ParticleSimulation.h"
#include <charconv>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
bool parseCount(std::string_view value, std::size_t& result) {
    if (value.empty()) return false;
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
    return parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size();
}
int usage() {
    std::cerr << "Usage: program [--frames positive-integer] [--particles 0-2000] [--seed 0-4294967295]\n";
    return 2;
}
}

int main(int argc, char** argv) {
    std::size_t frames = 0, particles = 0, seed = 1;
    bool seenFrames = false, seenParticles = false, seenSeed = false;
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 == argc) return usage();
        const std::string_view option(argv[i]), value(argv[i + 1]);
        if (option == "--frames" && !seenFrames) {
            if (!parseCount(value, frames) || frames == 0) return usage();
            seenFrames = true;
        } else if (option == "--particles" && !seenParticles) {
            if (!parseCount(value, particles) || particles > maxLiveParticles) return usage();
            seenParticles = true;
        } else if (option == "--seed" && !seenSeed) {
            if (!parseCount(value, seed) || seed > std::numeric_limits<std::uint32_t>::max()) return usage();
            seenSeed = true;
        } else return usage();
    }
    particleRandom().seed(static_cast<std::uint32_t>(seed));
    Engine engine;
    engine.run(frames, particles);
    return 0;
}
