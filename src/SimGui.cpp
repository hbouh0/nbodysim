#include "headers/SimGui.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

SimGui::SimGui(const sf::Font& font, sf::Vector2f position, float width)
    : m_font(font), m_pos(position), m_width(width), m_nextY(position.y + 35.f), m_statusText(font) {
    m_panelBg.setPosition(m_pos);
    m_panelBg.setFillColor(sf::Color(20, 22, 30, 200));
    m_panelBg.setOutlineThickness(1.f);
    m_panelBg.setOutlineColor(sf::Color(70, 75, 95));

    m_statusText.setCharacterSize(13);
    m_statusText.setFillColor(sf::Color(190, 240, 190));
    m_statusText.setPosition({m_pos.x + 12.f, m_pos.y + 10.f});

    UpdatePanelBounds();
}

void SimGui::AddSlider(const std::string& label, float minVal, float maxVal, float& target, bool isInt, std::function<void()> onChange) {
    m_sliders.push_back({
        label,
        minVal,
        maxVal,
        &target,
        {m_pos.x + 12.f, m_nextY},
        m_width - 24.f,
        false,
        isInt,
        std::move(onChange)
    });
    m_nextY += 45.f;
    UpdatePanelBounds();
}

void SimGui::AddButton(const std::string& label, std::function<void()> onClick, bool initialState, bool isToggle) {
    m_buttons.push_back({
        label,
        {m_pos.x + 12.f, m_nextY},
        {m_width - 24.f, 28.f},
        std::move(onClick),
        initialState,
        isToggle
    });
    m_nextY += 36.f;
    UpdatePanelBounds();
}

void SimGui::SetStatusText(const std::string& text) {
    m_statusText.setString(text);
}

void SimGui::UpdatePanelBounds() {
    m_panelBg.setSize({m_width, (m_nextY - m_pos.y) + 8.f});
}

void SimGui::HandleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    // 1. Handle Sliders
    for (auto& s : m_sliders) {
        sf::FloatRect hitBox({s.pos.x - 6.f, s.pos.y + 18.f}, {s.width + 12.f, 20.f});
        if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (press->button == sf::Mouse::Button::Left) {
                sf::Vector2f worldPos = window.mapPixelToCoords(press->position);
                if (hitBox.contains(worldPos)) {
                    s.dragging = true;
                }
            }
        } else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (release->button == sf::Mouse::Button::Left) {
                s.dragging = false;
            }
        }

        if (s.dragging) {
            float mouseX = window.mapPixelToCoords(sf::Mouse::getPosition(window)).x;
            float t = std::clamp((mouseX - s.pos.x) / s.width, 0.f, 1.f);
            float raw = s.minVal + t * (s.maxVal - s.minVal);
            *s.value = s.isInt ? std::round(raw) : raw;
            if (s.onChange) {
                s.onChange();
            }
        }
    }

    // 2. Handle Buttons
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button == sf::Mouse::Button::Left) {
            sf::Vector2f mousePos = window.mapPixelToCoords(press->position);
            for (auto& b : m_buttons) {
                if (sf::FloatRect(b.pos, b.size).contains(mousePos)) {
                    if (b.isToggle) {
                        b.active = !b.active;
                    }
                    if (b.onClick) {
                        b.onClick();
                    }
                }
            }
        }
    }
}

void SimGui::Draw(sf::RenderTarget& target) const {
    target.draw(m_panelBg);
    target.draw(m_statusText);

    for (const auto& s : m_sliders) {
        float range = std::max(s.maxVal - s.minVal, 1e-6f);
        float t = std::clamp((*s.value - s.minVal) / range, 0.f, 1.f);

        char buf[64];
        if (s.isInt || s.maxVal >= 100.f) {
            std::snprintf(buf, sizeof(buf), "%s: %.0f", s.label.c_str(), *s.value);
        } else {
            std::snprintf(buf, sizeof(buf), "%s: %.3f", s.label.c_str(), *s.value);
        }

        sf::Text text(m_font, buf, 13);
        text.setFillColor(sf::Color(220, 220, 230));
        text.setPosition(s.pos);
        target.draw(text);

        sf::RectangleShape track({s.width, 6.f});
        track.setPosition({s.pos.x, s.pos.y + 24.f});
        track.setFillColor(sf::Color(60, 65, 80));
        target.draw(track);

        sf::RectangleShape fill({s.width * t, 6.f});
        fill.setPosition({s.pos.x, s.pos.y + 24.f});
        fill.setFillColor(sf::Color(90, 170, 255));
        target.draw(fill);

        sf::CircleShape knob(7.f);
        knob.setOrigin({7.f, 7.f});
        knob.setPosition({s.pos.x + s.width * t, s.pos.y + 27.f});
        knob.setFillColor(s.dragging ? sf::Color::White : sf::Color(180, 215, 255));
        target.draw(knob);
    }

    for (const auto& b : m_buttons) {
        sf::RectangleShape box(b.size);
        box.setPosition(b.pos);
        box.setFillColor(b.active ? sf::Color(70, 140, 220) : sf::Color(55, 60, 75));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(sf::Color(110, 120, 145));
        target.draw(box);

        sf::Text text(m_font, b.label, 13);
        text.setFillColor(sf::Color::White);
        sf::FloatRect tb = text.getLocalBounds();
        text.setPosition({
            b.pos.x + (b.size.x - tb.size.x) * 0.5f - tb.position.x,
            b.pos.y + (b.size.y - tb.size.y) * 0.5f - tb.position.y
        });
        target.draw(text);
    }
}
