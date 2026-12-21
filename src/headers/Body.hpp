#pragma once


inline constexpr double BaseRadius = 4.0;
inline constexpr double kSofteningSq = 100.0;

struct Body {
    sf::Vector2<double> pos;
    sf::Vector2<double> vel;
    double mass = 1.0;
    sf::Vector2<double> force = {0.0, 0.0};
};