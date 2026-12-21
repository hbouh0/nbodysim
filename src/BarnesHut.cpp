#include "headers/BarnesHut.hpp"
#include <algorithm>
#include <cmath>

bool Quad::contains(const sf::Vector2<double>& p) const {
    return p.x >= corner.x && p.x <= corner.x + sidelength && p.y >= corner.y && p.y <= corner.y + sidelength;
}

Quad Quad::NW() const {
    const double q = sidelength * 0.5;
    return {{corner.x, corner.y}, q};
}

Quad Quad::NE() const {
    const double q = sidelength * 0.5;
    return {{corner.x + q, corner.y}, q};
}

Quad Quad::SW() const {
    const double q = sidelength * 0.5;
    return {{corner.x, corner.y + q}, q};
}

Quad Quad::SE() const {
    const double q = sidelength * 0.5;
    return {{corner.x + q, corner.y + q}, q};
}


BHTree::BHTree(const Quad& boundary) : quad(boundary) {}

bool BHTree::IsExternal() const {
    return !nw && !ne && !sw && !se;
}

void BHTree::Subdivide() {
    nw = std::make_unique<BHTree>(quad.NW());
    ne = std::make_unique<BHTree>(quad.NE());
    sw = std::make_unique<BHTree>(quad.SW());
    se = std::make_unique<BHTree>(quad.SE());
}

void BHTree::InsertIntoQuadrant(const Body& b) {
    if (quad.NW().contains(b.pos))      nw->Insert(b);
    else if (quad.NE().contains(b.pos)) ne->Insert(b);
    else if (quad.SW().contains(b.pos)) sw->Insert(b);
    else if (quad.SE().contains(b.pos)) se->Insert(b);
}

void BHTree::Insert(const Body& b) {
    if (!quad.contains(b.pos)) return;

    if (!hasbody) {
        body = b;
        hasbody = true;
        return;
    }

    if (IsExternal()) {
    const sf::Vector2<double> diff = b.pos - body.pos;
    if (diff.x * diff.x + diff.y * diff.y < 1e-12) {
        body.mass += b.mass;
        return;
    }
    Subdivide();
    InsertIntoQuadrant(body);
    }  

    const double totalMass = body.mass + b.mass;
    body.pos = (body.pos * body.mass + b.pos * b.mass) / totalMass;
    body.mass = totalMass;

    InsertIntoQuadrant(b);
}

void BHTree::UpdateForce(Body& target, double gravityConstant, double theta, double softeningSq, float damping) const {
    if (!hasbody) return;
    float dt = 1.f / 240.f;
    const sf::Vector2<double> delta = body.pos - target.pos;
    const double rawDistSq = delta.x * delta.x + delta.y * delta.y;

    if (IsExternal() && rawDistSq < 1e-12) return;

    const double width = quad.sidelength;
    // Prevent Barnes-Hut from approximating nodes that could overlap target's collision radius
    const double safeMargin = width + BaseRadius * 6.0;

    if (IsExternal() || (width * width < theta * theta * rawDistSq && rawDistSq > safeMargin * safeMargin)) {
        const double softDistSq = rawDistSq + softeningSq;
        const double invDist = 1.0 / std::sqrt(softDistSq);
        const double forceMag = gravityConstant * target.mass * body.mass * invDist * invDist;
        target.force += delta * (forceMag * invDist);

        if (IsExternal() && rawDistSq > 1e-12) {
            const double minDist = BaseRadius * (std::cbrt(target.mass) + std::cbrt(body.mass));
            if (rawDistSq < minDist * minDist) {
                const double dist = std::sqrt(rawDistSq);
                const sf::Vector2<double> normal = delta / dist;
                const double overlap = minDist - dist;

                // 1. Conservative spring repulsion
                const double effectiveG = std::clamp(gravityConstant, 30000.0, 120000.0);
                const double kRepel = 40.0 * effectiveG * (target.mass * body.mass) / (minDist * minDist);
                double normalForce = -kRepel * overlap;

                // 2. Stable relative velocity damping (only while approaching, capped by dt)
                if (damping > 0.0f) {
                    const sf::Vector2<double> relVel = body.vel - target.vel;
                    const double vRelNormal = relVel.x * normal.x + relVel.y * normal.y;
                    if (vRelNormal < 0.0) { // Approaching
                        const double reducedMass = (target.mass * body.mass) / (target.mass + body.mass);
                        const double cCrit = 2.0 * std::sqrt(kRepel * reducedMass);
                        double dampForce = (static_cast<double>(damping) * cCrit) * vRelNormal; // Negative

                        // Cap magnitude so a single dt step cannot overshoot vRelNormal = 0
                        const double maxDampForce = (reducedMass * -vRelNormal) / dt;
                        dampForce = std::max(dampForce, -maxDampForce);

                        normalForce += dampForce;
                    }
                }

                target.force += normalForce * normal;
            }
        }
    } else {
        nw->UpdateForce(target, gravityConstant, theta, softeningSq, damping);
        ne->UpdateForce(target, gravityConstant, theta, softeningSq, damping);
        sw->UpdateForce(target, gravityConstant, theta, softeningSq, damping);
        se->UpdateForce(target, gravityConstant, theta, softeningSq, damping);
    }
}


void BHTree::CalculateGravitationalForces(std::vector<Body>& bodies, double gravityConstant, float damping, double theta, double softeningSq) {
    if (bodies.empty()) return;
    
    double minX = bodies[0].pos.x, maxX = minX;
    double minY = bodies[0].pos.y, maxY = minY;
    for (const auto& b : bodies) {
        minX = std::min(minX, b.pos.x);
        maxX = std::max(maxX, b.pos.x);
        minY = std::min(minY, b.pos.y);
        maxY = std::max(maxY, b.pos.y);
    }

    const double sideLength = std::max(maxX - minX, maxY - minY) + 2.0;
    const sf::Vector2<double> corner{minX - 1.0, minY - 1.0};

    BHTree root(Quad{corner, sideLength});
    for (const auto& b : bodies) {
        root.Insert(b);
    }

    for (auto& b : bodies) {
        b.force = {0.0, 0.0};
        root.UpdateForce(b, gravityConstant, theta, softeningSq, damping);
    }


}
