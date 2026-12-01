#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>

namespace gui {

/**
 * @brief Wooden push button with a gold frame; brightens and lifts on hover.
 */
class Button {
public:
    /// Visual variant.
    enum class Style {
        Primary, ///< brown wood (main action)
        Danger   ///< dark crimson (quit)
    };

    /**
     * @param center Centre of the button
     * @param size   Width and height
     * @param label  Text on the button
     * @param font   Font of the label (must outlive the button)
     * @param style  Colour variant
     */
    Button(sf::Vector2f center, sf::Vector2f size, const sf::String& label, const sf::Font& font,
           Style style = Style::Primary);

    /// Draws the button; @p mouse (target coordinates) decides the hover look.
    void draw(sf::RenderTarget& target, sf::Vector2f mouse) const;

    /// True if @p point (target coordinates) lies inside the button.
    [[nodiscard]] bool contains(sf::Vector2f point) const;

private:
    sf::Vector2f center_;
    sf::Vector2f size_;
    Style style_;
    sf::Text text_;
};

} // namespace gui
