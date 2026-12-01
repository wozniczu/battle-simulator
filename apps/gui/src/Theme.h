#pragma once

#include <optional>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>

#include <battlesim/Types.h>

#include "ResourceManager.h"

namespace gui {

/// Colours of the medieval "parchment, wood and gold" look shared by all widgets.
namespace palette {
inline const sf::Color kParchment{236, 220, 180, 242};
inline const sf::Color kParchmentDark{214, 192, 146, 255};
inline const sf::Color kInk{58, 36, 18};
inline const sf::Color kWood{96, 60, 30};
inline const sf::Color kWoodLight{128, 84, 44};
inline const sf::Color kWoodDark{52, 32, 16};
inline const sf::Color kGold{214, 172, 58};
inline const sf::Color kGoldLight{246, 214, 120};
inline const sf::Color kShadow{0, 0, 0, 90};
inline const sf::Color kBlue{46, 84, 170};
inline const sf::Color kRed{172, 44, 40};
inline const sf::Color kCrimsonButton{120, 34, 28};
} // namespace palette

/// Colour of a team (banner, slider fill, HUD).
sf::Color teamColor(battlesim::Team team);

/**
 * @brief Fonts used by the interface.
 *
 * `title` (alpha_echo) has only upper-case ASCII glyphs, so it is used for headings
 * without Polish letters; `ui` (Raleway Black) covers everything else.
 */
struct Theme {
    const sf::Font& title; ///< Decorative heading font
    const sf::Font& ui;    ///< Text font with Polish characters

    /// Loads both fonts; throws std::runtime_error if the UI font is missing.
    static Theme load(ResourceManager& resources);
};

/// Rectangle with rounded corners of @p radius, positioned at the origin.
sf::ConvexShape roundedRect(sf::Vector2f size, float radius, unsigned pointsPerCorner = 6);

/**
 * @brief Draws a framed parchment panel: drop shadow, wooden border, thin gold inlay.
 * @param header Optional coloured header strip of @p headerHeight pixels.
 */
void drawPanel(sf::RenderTarget& target, sf::FloatRect rect, std::optional<sf::Color> header = std::nullopt,
               float headerHeight = 0.f);

/// Text with a dark outline, centred on @p center.
sf::Text centeredText(const sf::Font& font, const sf::String& s, unsigned size, sf::Vector2f center,
                      sf::Color fill, float outline = 0.f, sf::Color outlineColor = palette::kWoodDark);

} // namespace gui
