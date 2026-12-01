#pragma once


#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Window/Event.hpp>

namespace gui {

/**
 * @brief Horizontal slider for choosing an integer in [min, max].
 */
class Slider {
public:
    /**
     * @param origin Left end of the axis (vertical centre)
     * @param min    Smallest value
     * @param max    Largest value
     * @param value  Initial value
     * @param font   Font of the value labels (must outlive the slider)
     */
    Slider(sf::Vector2f origin, int min, int max, int value, const sf::Font& font);

    /// Reacts to mouse press/move/release events.
    void handleEvent(const sf::Event& event);
    /// Draws the axis, the knob and the min/max/current value labels.
    void draw(sf::RenderWindow& window);

    /// Currently selected value.
    [[nodiscard]] int value() const { return value_; }
    /// Sets the value (clamped to [min, max]) and moves the knob.
    void setValue(int value);

private:
    void dragTo(float mouseX);
    void drawLabel(sf::RenderWindow& window, const sf::String& s, sf::Vector2f pos, unsigned size);

    static constexpr float kAxisWidth = 200.f;
    static constexpr float kAxisHeight = 10.f;
    static constexpr float kKnobWidth = 20.f;
    static constexpr float kKnobHeight = 30.f;

    sf::Vector2f origin_;
    int min_;
    int max_;
    int value_;
    bool dragging_ = false;
    sf::RectangleShape axis_;
    sf::RectangleShape knob_;
    sf::Text label_;
};

} // namespace gui
