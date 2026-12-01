#pragma once

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>

namespace gui {

/**
 * @brief Rectangular push button with a hover effect.
 */
class Button {
public:
    /**
     * @param center Centre of the button
     * @param size   Width and height
     * @param label  Text on the button
     * @param font   Font of the label (must outlive the button)
     */
    Button(sf::Vector2f center, sf::Vector2f size, const sf::String& label, const sf::Font& font);

    /// Updates the hover highlight from the mouse position and draws the button.
    void draw(sf::RenderWindow& window);

    /// True if @p point (window coordinates) lies inside the button.
    [[nodiscard]] bool contains(sf::Vector2f point) const;

private:
    sf::RectangleShape shape_;
    sf::Text text_;
};

} // namespace gui
