#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Window/Event.hpp>

namespace gui {

/**
 * @brief Horizontal slider for choosing an integer in [min, max].
 *
 * Drawn as a carved groove filled with the team colour up to a gold knob, with the
 * current value in a small plaque on the right. The mouse wheel also changes it.
 */
class Slider {
public:
    static constexpr float kTrackWidth = 180.f;  ///< Length of the groove
    static constexpr float kPlaqueWidth = 52.f;  ///< Width of the value plaque

    /**
     * @param origin Left end of the groove (vertical centre)
     * @param min    Smallest value
     * @param max    Largest value
     * @param value  Initial value
     * @param font   Font of the value (must outlive the slider)
     * @param fill   Colour of the filled part of the groove
     */
    Slider(sf::Vector2f origin, int min, int max, int value, const sf::Font& font, sf::Color fill);

    /// Reacts to mouse press/move/release and wheel events.
    void handleEvent(const sf::Event& event);
    /// Draws the slider; @p mouse (target coordinates) decides the hover look.
    void draw(sf::RenderTarget& target, sf::Vector2f mouse) const;

    /// Currently selected value.
    [[nodiscard]] int value() const { return value_; }
    /// Sets the value (clamped to [min, max]).
    void setValue(int value);

private:
    [[nodiscard]] sf::Vector2f knobCenter() const;
    [[nodiscard]] bool hitsControl(sf::Vector2f p) const;
    void dragTo(float mouseX);

    static constexpr float kTrackHeight = 12.f;
    static constexpr float kKnobRadius = 13.f;

    sf::Vector2f origin_;
    int min_;
    int max_;
    int value_;
    bool dragging_ = false;
    sf::Color fill_;
    const sf::Font& font_;
};

} // namespace gui
