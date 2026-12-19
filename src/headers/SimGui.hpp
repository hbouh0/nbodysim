#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>
#include <vector>

class SimGui {
public:
    SimGui(const sf::Font& font, sf::Vector2f position = {10.f, 10.f}, float width = 225.f);

    void AddSlider(const std::string& label, float minVal, float maxVal, float& target, bool isInt = false, std::function<void()> onChange = {});
    void AddButton(const std::string& label, std::function<void()> onClick, bool initialState = false, bool isToggle = false);
    void SetStatusText(const std::string& text);

    void HandleEvent(const sf::Event& event, const sf::RenderWindow& window);
    void Draw(sf::RenderTarget& target) const;

private:
    struct Slider {
        std::string label;
        float minVal;
        float maxVal;
        float* value;
        sf::Vector2f pos;
        float width;
        bool dragging = false;
        bool isInt = false;
        std::function<void()> onChange;
    };

    struct Button {
        std::string label;
        sf::Vector2f pos;
        sf::Vector2f size;
        std::function<void()> onClick;
        bool active = false;
        bool isToggle = false;
    };

    void UpdatePanelBounds();

    const sf::Font& m_font;
    sf::Vector2f m_pos;
    float m_width;
    float m_nextY;

    sf::RectangleShape m_panelBg;
    sf::Text m_statusText;
    std::vector<Slider> m_sliders;
    std::vector<Button> m_buttons;
};
