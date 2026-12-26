#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>

// One world unit is one pixel, with the origin at the target's center
// and positive y pointing upwards. Clamp transient zero sizes.
inline sf::View particleView(sf::Vector2u size) {
    sf::View view;
    view.setCenter(0.0f, 0.0f);
    view.setSize(static_cast<float>(std::max(size.x, 1u)),
                 -static_cast<float>(std::max(size.y, 1u)));
    return view;
}
