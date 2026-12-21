#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>
#include <vector>
#include "headers/Body.hpp"

struct Quad {
    sf::Vector2<double> corner;
    double sidelength;

    bool contains(const sf::Vector2<double>& p) const;
    Quad NW() const;
    Quad NE() const;
    Quad SW() const;
    Quad SE() const;
};

class BHTree {
private:
    Body body;
    Quad quad;
    std::unique_ptr<BHTree> nw;
    std::unique_ptr<BHTree> ne;
    std::unique_ptr<BHTree> sw;
    std::unique_ptr<BHTree> se;
    
    bool hasbody;

    bool IsExternal() const;
    void Subdivide();
    void InsertIntoQuadrant(const Body& b);

public:
    explicit BHTree(const Quad& q);

    void Insert(const Body& b);
    void UpdateForce(Body& b, double gravityConstant, double theta, double kSoftener, float damping) const;


    static void CalculateGravitationalForces(std::vector<Body>& bodies, double gravityConstant, float damping, double theta = 0.5, double kSoftener = 100.0);

};