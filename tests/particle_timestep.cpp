#include "Particle.h"
#include "ParticleSimulation.h"
#include "ParticleCoordinates.h"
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
    ParticleRandom reference(5489);
    require(reference.next() == 3499211612u && reference.next() == 581869302u,
            "standard mt19937 reference output");
    reference.seed(42);
    for (int i = 0; i < 1000; ++i) {
        require(reference.below(26) < 26, "bounded random range");
        const float value = reference.unit();
        require(value >= 0 && value < 1, "unit random range");
    }
    FixedSizeTarget target;
    particleRandom().seed(1);
    Particle transformTests(target, 4, {640, 640});
    require(transformTests.unitTests(), "legacy matrix and particle transform checks");
    particleRandom().seed(123);
    Particle coarse(target, 8, {640, 640});
    particleRandom().seed(123);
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
    // Decimals expressed as float input still accumulate in double precision.
    // The exact supplied durations at these rates reach or exceed TTL.
    for (int hz : {30, 60, 240, 1000}) {
        std::vector<Particle> timed;
        timed.emplace_back(target, 3, sf::Vector2i{640, 640});
        const float step = 1.0f / hz;
        for (int i = 0; i < 5 * hz - 1; ++i) advanceParticles(timed, step);
        require(timed.size() == 1, "particle expired before its lifetime elapsed");
        require(std::abs(timed.front().getTTL() - (TTL - double(step) * (5 * hz - 1))) < 1e-10,
                "remaining lifetime drifted from elapsed step sum");
        advanceParticles(timed, step);
        require(timed.empty(), "lifetime rounding delayed expiry by a frame");
    }
    Particle tinyStep(target, 3, {640, 640});
    constexpr float smallDt = 1e-8f;
    for (int i = 0; i < 1000; ++i) tinyStep.update(smallDt);
    require(std::abs(tinyStep.getTTL() - (TTL - double(smallDt) * 1000)) < 1e-10,
            "small positive steps must consume lifetime");
    std::vector<Particle> particles;
    particleRandom().seed(42);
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
    for (int count : {0, 1, 2, -1}) {
        bool rejected = false;
        try { Particle invalid(target, count, {640, 640}); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "invalid polygon point count must be rejected");
    }
    for (int count : {3, 4, 25}) {
        particleRandom().seed(19);
        Particle polygon(target, count, {640, 640});
        const auto center = polygon.getCenter();
        for (int i = 0; i < count; ++i) {
            auto a = polygon.getVertexPosition(i) - center;
            auto b = polygon.getVertexPosition((i + 1) % count) - center;
            double angle = std::atan2(double(a.x) * b.y - double(a.y) * b.x,
                                      double(a.x) * b.x + double(a.y) * b.y);
            require(std::abs(angle - 2.0 * std::acos(-1.0) / count) < 1e-5,
                    "perimeter points must be distinct and evenly spaced by angle");
        }
    }
    // Reference the original matrix composition around a nonzero center.
    particleRandom().seed(81);
    const float omega = particleRandom().unit() * std::acos(-1.0);
    particleRandom().seed(81);
    Particle affine(target, 50, {400, 700});
    const auto oldCenter = affine.getCenter();
    std::vector<sf::Vector2f> oldVertices;
    for (int i = 0; i < 50; ++i) oldVertices.push_back(affine.getVertexPosition(i));
    constexpr float dt = 0.25f;
    affine.update(dt);
    const auto newCenter = affine.getCenter();
    const double scale = std::pow(SCALE, dt * 60.0);
    const double angle = dt * omega;
    for (int i = 0; i < 50; ++i) {
        const auto v = oldVertices[i] - oldCenter;
        const sf::Vector2f expected(
            newCenter.x + scale * (std::cos(angle) * v.x - std::sin(angle) * v.y),
            newCenter.y + scale * (std::sin(angle) * v.x + std::cos(angle) * v.y));
        require(distance(affine.getVertexPosition(i), expected) < 0.0005f, "affine motion geometry");
    }
    std::vector<Particle> bursts;
    const sf::Vector2i click{400, 700};
    require(spawnParticleBurst(bursts, target, click, 0) == 0 && bursts.empty(), "zero burst capacity");
    require(spawnParticleBurst(bursts, target, click, 12) == 5, "ordinary burst");
    require(spawnParticleBurst(bursts, target, click, 12) == 5, "second burst");
    require(spawnParticleBurst(bursts, target, click, 12) == 2 && bursts.size() == 12, "partial burst at capacity");
    particleRandom().seed(987);
    const auto nextRandom = particleRandom().next();
    particleRandom().seed(987);
    require(spawnParticleBurst(bursts, target, click, 12) == 0, "full scene rejects burst");
    require(spawnParticleBurst(bursts, target, click, 10) == 0, "lower limit must not underflow");
    require(particleRandom().next() == nextRandom, "rejected bursts must consume no randomness");
    advanceParticles(bursts, TTL);
    require(bursts.empty(), "expired particles free capacity");
    require(spawnParticleBurst(bursts, target, click, 12) == 5, "spawn after expiry");
    bursts.clear();
    for (std::size_t i = 0; i < maxLiveParticles / particlesPerBurst + 10; ++i)
        spawnParticleBurst(bursts, target, click);
    require(bursts.size() == maxLiveParticles, "repeated clicks must respect default live limit");
    bursts.clear();
    spawnParticleBurst(bursts, target, click);
    const auto pausedCenter = bursts.front().getCenter();
    const auto pausedVertex = bursts.front().getVertexPosition(0);
    advanceParticles(bursts, 10.0f, true);
    require(bursts.size() == 5 && bursts.front().getTTL() == TTL, "paused lifetime must not expire");
    require(distance(bursts.front().getCenter(), pausedCenter) == 0 &&
            distance(bursts.front().getVertexPosition(0), pausedVertex) == 0, "paused geometry must not change");
    advanceParticles(bursts, 0.5f, false);
    require(bursts.front().getTTL() == TTL - 0.5f, "resume advances only current elapsed time");
    advanceParticles(bursts, 1.0f, true);
    require(bursts.front().getTTL() == TTL - 0.5f, "subsequent pause");
    // A long interval (e.g. window drag or scheduler stall) precedes
    // the next click. Existing particles expire; new ones begin at full TTL.
    bursts.clear();
    spawnParticleBurst(bursts, target, click);
    advanceSceneFrame(bursts, 10.0f, false, [&] {
        require(bursts.empty(), "expired prior particles must free capacity before click");
        spawnParticleBurst(bursts, target, click);
    });
    require(bursts.size() == 5 && bursts.front().getTTL() == TTL,
            "new burst must not inherit prior frame time");
    const auto frameCenter = bursts.front().getCenter();
    bool paused = true;
    advanceSceneFrame(bursts, 5.0f, paused, [&] { paused = false; });
    require(bursts.front().getTTL() == TTL &&
            distance(bursts.front().getCenter(), frameCenter) == 0,
            "resume event must not apply the preceding paused interval");
    advanceSceneFrame(bursts, 0.5f, paused, [&] { paused = true; });
    require(bursts.front().getTTL() == TTL - 0.5f,
            "pause event must retain elapsed running time");
    advanceSceneFrame(bursts, 5.0f, paused, [&] {});
    require(bursts.front().getTTL() == TTL - 0.5f, "paused next frame remains frozen");
    std::vector<Particle> scene;
    scene.emplace_back(target, 25, sf::Vector2i{640, 640});
    scene.emplace_back(target, 25, sf::Vector2i{1282, 640});
    scene.emplace_back(target, 25, sf::Vector2i{1400, 640});
    scene.emplace_back(target, 25, sf::Vector2i{3000, 3000});
    std::vector<sf::Vertex> visible;
    const auto smallBounds = particleViewBounds(particleView({1280, 1280}));
    buildVisibleScene(scene, smallBounds, visible);
    require(visible.size() == 150, "only fully offscreen particles should be skipped");
    const auto largerBounds = particleViewBounds(particleView({1600, 1280}));
    buildVisibleScene(scene, largerBounds, visible);
    require(visible.size() == 225, "resize restores previously offscreen particles");
    require(scene.size() == 4 && scene.back().getTTL() == TTL, "culling must not affect simulation");
    std::cout << "Particle timestep regressions passed\n";
}
