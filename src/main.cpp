#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>
#include "headers/SimGui.hpp"
#include "headers/Body.hpp"
#include "headers/BarnesHut.hpp"

constexpr unsigned int kWidth = 1300;
constexpr unsigned int kHeight = 700;
constexpr float kFixedDt = 1.f / 240.f;
// constexpr float kSofteningSq = 100.0;

char statusBuf[64];



sf::Color SpeedToColor(double speed, double maxSpeed = 400.0) {
    float t = static_cast<float>(std::clamp(speed / std::max(maxSpeed, 1.0), 0.0, 1.0));
    std::uint8_t r = static_cast<std::uint8_t>(255.f * std::clamp(2.f * t - 0.5f, 0.f, 1.f));
    std::uint8_t g = static_cast<std::uint8_t>(255.f * (1.f - std::abs(2.f * t - 1.f)));
    std::uint8_t b = static_cast<std::uint8_t>(255.f * std::clamp(1.5f - 2.f * t, 0.f, 1.f));
    return sf::Color(r, g, b);
}

void DrawForceArrows(sf::RenderTarget& target, const std::vector<Body>& bodies, float scale) {
    sf::VertexArray shafts(sf::PrimitiveType::Lines);
    sf::VertexArray heads(sf::PrimitiveType::Triangles);
    const sf::Color arrowColor = sf::Color::Yellow;

    for (const auto& b : bodies) {
        sf::Vector2f start(static_cast<float>(b.pos.x), static_cast<float>(b.pos.y));
        sf::Vector2f vec(static_cast<float>(b.force.x) * scale, static_cast<float>(b.force.y) * scale);
        float len = std::hypot(vec.x, vec.y);
        if (len < 2.f) continue;

        if (len > 150.f) {
            vec *= (150.f / len);
            len = 150.f;
        }
        sf::Vector2f end = start + vec;

        shafts.append({start, arrowColor});
        shafts.append({end, arrowColor});

        sf::Vector2f dir = vec / len;
        sf::Vector2f perp(-dir.y, dir.x);
        float headSize = 8.f;
        heads.append({end, arrowColor});
        heads.append({end - dir * headSize + perp * (headSize * 0.5f), arrowColor});
        heads.append({end - dir * headSize - perp * (headSize * 0.5f), arrowColor});
    }

    target.draw(shafts);
    target.draw(heads);
}

std::vector<Body> MakeBodies(std::size_t n, std::uint32_t seed = 42) {
    std::mt19937 rng{seed};
    std::uniform_real_distribution<float> distVel(-200.f, 200.f);
    std::uniform_real_distribution<float> distMass(0.5f, 10.f);

    std::vector<Body> bodies;
    bodies.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float mass = distMass(rng);
        const float radius = BaseRadius * std::cbrt(mass);
        const float maxX = static_cast<float>(kWidth) - radius;
        const float maxY = static_cast<float>(kHeight) - radius;

        std::uniform_real_distribution<float> distX(radius, maxX);
        std::uniform_real_distribution<float> distY(radius, maxY);
        bodies.push_back({{distX(rng), distY(rng)}, {distVel(rng), distVel(rng)}, mass, {0.0, 0.0}});
    }
    return bodies;
}

void BounceAxis(double& pos, double& vel, double minPos, double maxPos) {
    if (pos < minPos) {
        // pos = minPos;
        vel = std::abs(vel);
    } else if (pos > maxPos) {
        // pos = maxPos;
        vel = -std::abs(vel);
    }
}

double EnergyCalc(const std::vector<Body>& bodies, float Gravityconst) {
    double kineticEnergy = 0.0;
    double gravitationalpotentialEnergy = 0.0;
    const std::size_t n = bodies.size();
    for (std::size_t i = 0; i < n; ++i) {
        const Body& currentbody = bodies[i];
        kineticEnergy += 0.5 * currentbody.mass * (currentbody.vel.x * currentbody.vel.x + currentbody.vel.y * currentbody.vel.y);
        
        // for (std::size_t j = i + 1; j < n; ++j) {
        //     const Body& secondbody = bodies[j];
        //     sf::Vector2<double> distvec = currentbody.pos - secondbody.pos;
        //     double distance = std::sqrt(distvec.x * distvec.x + distvec.y * distvec.y);
        //     gravitationalpotentialEnergy -= Gravityconst * secondbody.mass * currentbody.mass / distance;
        // }
    }

    const double TotalEnergy = kineticEnergy + gravitationalpotentialEnergy;
    return TotalEnergy;
}



void CollideBodies(Body& a, Body& b, float damp) {
    const sf::Vector2<double> delta = b.pos - a.pos;
    const double distSq = delta.x * delta.x + delta.y * delta.y;
    const double minDist = BaseRadius * (std::cbrt(a.mass) + std::cbrt(b.mass));
    if (distSq < minDist * minDist && distSq > 0.0) {
        const double dist = std::sqrt(distSq);
        const sf::Vector2<double> normal = delta / dist;
        const double relativeVel = (b.vel - a.vel).x * normal.x + (b.vel - a.vel).y * normal.y;
        if (relativeVel < 0.0) {
            const double impulse = 2.0 * (a.mass * b.mass / (a.mass + b.mass)) * relativeVel;
            a.vel += impulse * normal / (a.mass * damp);
            b.vel -= impulse * normal / (b.mass * damp);
        }
		// const double overlap = minDist - dist;
        // a.pos -= b.mass/(a.mass + b.mass) * overlap * normal;
        // b.pos += a.mass/(a.mass + b.mass) * overlap * normal;
    }
}

void CheckCollisions(std::vector<Body>& bodies, float damp) {
    const std::size_t n = bodies.size();
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            CollideBodies(bodies[i], bodies[j], damp);
        }
    }
}

void CalculateGravitationalForces(std::vector<Body>& bodies, float gravityConstant) {
    for (auto& b : bodies) {
        b.force = {0.0, 0.0};
    }

    const std::size_t n = bodies.size();
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            sf::Vector2<double> distance = bodies[j].pos - bodies[i].pos;
            double distSq = distance.x * distance.x + distance.y * distance.y;
            if (distSq > 0.0) {
                double forceMagnitude = gravityConstant * (bodies[i].mass * bodies[j].mass) / distSq;
                sf::Vector2<double> forceDirection = distance / std::sqrt(distSq);
                sf::Vector2<double> force = forceMagnitude * forceDirection;

                bodies[i].force += force;
                bodies[j].force -= force;
            }
        }
    }

    // for (auto& b : bodies) {
    //     sf::Vector2<double> acceleration = b.force / b.mass;
    //     b.vel += acceleration * dt;
    // }
}

void UpdateBodies(std::vector<Body>& bodies, double dt, float gravityConstant, double damp) {
    for (Body& b : bodies) {
        b.vel += 0.5 * (b.force / b.mass) * dt;
        b.pos += b.vel * dt;
    }
    BHTree::CalculateGravitationalForces(bodies, gravityConstant, damp);
    for (Body& b : bodies) {
        b.vel += 0.5 * (b.force / b.mass) * dt;

        const double radius = BaseRadius * std::cbrt(b.mass);
        const double maxX = static_cast<double>(kWidth) - radius;
        const double maxY = static_cast<double>(kHeight) - radius;

        BounceAxis(b.pos.x, b.vel.x, radius, maxX);
        BounceAxis(b.pos.y, b.vel.y, radius, maxY);
    }
    // CheckCollisions(bodies, damp);
}

int main() {
    sf::RenderWindow window(sf::VideoMode({kWidth, kHeight}), "N-Body");
    window.setVerticalSyncEnabled(true);

    sf::Font font;
    if (!font.openFromFile("assets/static/Roboto-Black.ttf")) {
        if (!font.openFromFile("../assets/static/Roboto-Black.ttf")) {
            return 1;
        }
    }

    
    
    float gravityConstant = 10000.f;
    float timeScale = 1.f;
    float bodyCountFloat = 100.f;
    float arrowScale = 0.02f;
    float maxColorSpeed = 400.f;
    float collisionDamping = 0.1f;
    std::uint32_t seed = 42;
    bool paused = false;
    bool showArrows = false;

    auto bodies = MakeBodies(static_cast<std::size_t>(bodyCountFloat), seed);
    BHTree::CalculateGravitationalForces(bodies, gravityConstant, collisionDamping);
    double initialEnergy = EnergyCalc(bodies, gravityConstant);

    SimGui gui(font);
    gui.AddSlider("Gravity (G)", 0.f, 50000.f, gravityConstant, false, [&]() {
        BHTree::CalculateGravitationalForces(bodies, gravityConstant, collisionDamping);
        initialEnergy = EnergyCalc(bodies, gravityConstant);
    });
    gui.AddSlider("Time Scale", 0.1f, 4.f, timeScale);
    gui.AddSlider("Bodies (Reset)", 2.f, 1000.f, bodyCountFloat, true);
    gui.AddSlider("Arrow Scale", 0.001f, 0.2f, arrowScale);
    gui.AddSlider("Color Max Speed", 50.f, 1200.f, maxColorSpeed);
    gui.AddSlider("Damping", 0.f, 1.f, collisionDamping);

    gui.AddButton("Pause / Resume", [&]() { paused = !paused; }, false, true);
    gui.AddButton("Toggle Force Arrows", [&]() { showArrows = !showArrows; }, true, true);
    gui.AddButton("Reset Simulation", [&]() {
        bodies = MakeBodies(static_cast<std::size_t>(bodyCountFloat), ++seed);
        BHTree::CalculateGravitationalForces(bodies, gravityConstant, collisionDamping);
        initialEnergy = EnergyCalc(bodies, gravityConstant);
    });

    sf::Clock clock;
    float accumulator = 0.f;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            gui.HandleEvent(*event, window);
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        float frameDt = std::min(clock.restart().asSeconds(), 0.1f);
        if (!paused) {
            accumulator += frameDt * timeScale;
            while (accumulator >= kFixedDt) {
                UpdateBodies(bodies, kFixedDt, gravityConstant, collisionDamping);
                accumulator -= kFixedDt;
            }
        } else {
            BHTree::CalculateGravitationalForces(bodies, gravityConstant, collisionDamping);
        }

        window.clear(sf::Color(14, 15, 20));

        for (const auto& b : bodies) {
            const float r = static_cast<float>(BaseRadius * std::cbrt(b.mass));
            const double speed = std::hypot(b.vel.x, b.vel.y);
            sf::CircleShape dot(r, 24);
            dot.setOrigin({r, r});
            dot.setFillColor(SpeedToColor(speed, maxColorSpeed));
            dot.setPosition({static_cast<float>(b.pos.x), static_cast<float>(b.pos.y)});
            window.draw(dot);
        }

        if (showArrows) {
            DrawForceArrows(window, bodies, arrowScale);
        }

        std::snprintf(statusBuf, sizeof(statusBuf), "Energy Drift: %.1f", EnergyCalc(bodies, gravityConstant) - initialEnergy);
        gui.SetStatusText(statusBuf);
        gui.Draw(window);

        window.display();
    }
}
