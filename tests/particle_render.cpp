#include "Particle.h"
#include "ParticleCoordinates.h"
#include "ParticleSimulation.h"
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <stdexcept>

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
sf::Image render(sf::RenderTexture& target, const Particle& particle) {
    target.clear(sf::Color::Black);
    target.draw(particle);
    target.display();
    return target.getTexture().copyToImage();
}
int main() {
    sf::RenderTexture first, second;
    require(first.create(400, 240), "initial render texture");
    require(second.create(640, 480), "resized render texture");
    first.setView(particleView(first.getSize()));
    second.setView(particleView(second.getSize()));
    particleRandom().seed(7);
    Particle particle(first, 32, {210, 110});
    require(particle.getCenter().x > 9.9f && particle.getCenter().x < 10.1f &&
            particle.getCenter().y > 9.9f && particle.getCenter().y < 10.1f, "click position conversion");
    const auto original = render(first, particle);
    const auto resized = render(second, particle);
    unsigned drawn = 0, mismatch = 0;
    for (unsigned y = 0; y < 240; ++y)
        for (unsigned x = 0; x < 400; ++x) {
            const auto a = original.getPixel(x, y);
            const auto b = resized.getPixel(x + 120, y + 120);
            if (a != sf::Color::Black) ++drawn;
            if (std::abs(int(a.r) - int(b.r)) > 3 || std::abs(int(a.g) - int(b.g)) > 3 ||
                std::abs(int(a.b) - int(b.b)) > 3) ++mismatch;
        }
    require(drawn > 100, "scene should contain a visible particle");
    require(mismatch < drawn / 20, "resize must preserve geometry and translate center");
    const auto mapped = second.mapCoordsToPixel(particle.getCenter());
    require(std::abs(mapped.x - 330) <= 1 && std::abs(mapped.y - 230) <= 1, "resized mapping");
    particleRandom().seed(9);
    Particle triangle(first, 3, {200, 120});
    const auto triangleImage = render(first, triangle);
    const auto center = triangle.getCenter();
    const auto a = triangle.getVertexPosition(0);
    const auto b = triangle.getVertexPosition(2);
    const auto interior = (center + a + b) / 3.0f;
    const auto point = first.mapCoordsToPixel(interior);
    require(triangleImage.getPixel(point.x, point.y) != sf::Color::Black,
            "final perimeter sector must be drawn");
    // Compare a single scene batch against individual fans, including overlap.
    particleRandom().seed(12);
    Particle overlap(first, 17, {215, 120});
    first.clear(sf::Color::Black);
    first.draw(triangle);
    first.draw(overlap);
    first.display();
    const auto separate = first.getTexture().copyToImage();
    std::vector<sf::Vertex> batch;
    triangle.appendTriangles(batch);
    overlap.appendTriangles(batch);
    require(batch.size() == 60, "batch must have one triangle per perimeter vertex");
    first.clear(sf::Color::Black);
    first.draw(batch.data(), batch.size(), sf::Triangles);
    first.display();
    const auto combined = first.getTexture().copyToImage();
    unsigned different = 0;
    for (unsigned y = 0; y < 240; ++y)
        for (unsigned x = 0; x < 400; ++x) {
            const auto a = separate.getPixel(x, y);
            const auto b = combined.getPixel(x, y);
            if (std::abs(int(a.r) - int(b.r)) > 3 || std::abs(int(a.g) - int(b.g)) > 3 ||
                std::abs(int(a.b) - int(b.b)) > 3) ++different;
        }
    require(different < 10, "batched scene must match ordered particle fans");
    std::vector<Particle> scene;
    scene.emplace_back(first, 25, sf::Vector2i{200, 120});
    scene.emplace_back(first, 25, sf::Vector2i{-2, 120});
    scene.emplace_back(first, 25, sf::Vector2i{485, 120});
    scene.emplace_back(first, 25, sf::Vector2i{1500, 1200});
    for (auto* target : {&first, &second}) {
        target->clear(sf::Color::Black);
        for (const auto& part : scene) target->draw(part);
        target->display();
        const auto uncull = target->getTexture().copyToImage();
        buildVisibleScene(scene, particleViewBounds(target->getView()), batch);
        require(batch.size() == (target == &first ? 150u : 225u), "visible scene vertex count");
        target->clear(sf::Color::Black);
        target->draw(batch.data(), batch.size(), sf::Triangles);
        target->display();
        const auto culled = target->getTexture().copyToImage();
        unsigned mismatches = 0;
        for (unsigned y = 0; y < target->getSize().y; ++y)
            for (unsigned x = 0; x < target->getSize().x; ++x) {
                const auto a = uncull.getPixel(x, y), b = culled.getPixel(x, y);
                if (std::abs(int(a.r) - int(b.r)) > 3 || std::abs(int(a.g) - int(b.g)) > 3 ||
                    std::abs(int(a.b) - int(b.b)) > 3) ++mismatches;
            }
        require(mismatches < 10, "culled rendering must preserve partial and resized geometry");
    }
    std::cout << "Render resize regression passed; drawn pixels " << drawn << ", mismatches " << mismatch << '\n';
}
