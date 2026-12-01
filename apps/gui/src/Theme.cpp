#include "Theme.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace gui {

sf::Color teamColor(battlesim::Team team) {
    return team == battlesim::Team::Blue ? palette::kBlue : palette::kRed;
}

Theme Theme::load(ResourceManager& resources) {
    const sf::Font* ui = resources.font("fonts/Raleway-Black.ttf");
    if (!ui) throw std::runtime_error("UI font assets/fonts/Raleway-Black.ttf not found");
    const sf::Font* title = resources.font("fonts/alpha_echo.ttf");
    return Theme{title ? *title : *ui, *ui};
}

sf::ConvexShape roundedRect(sf::Vector2f size, float radius, unsigned pointsPerCorner) {
    radius = std::min(radius, std::min(size.x, size.y) / 2.f);
    const unsigned n = std::max(1u, pointsPerCorner);
    sf::ConvexShape shape(4 * n);
    const sf::Vector2f centers[4] = {{size.x - radius, radius},
                                     {size.x - radius, size.y - radius},
                                     {radius, size.y - radius},
                                     {radius, radius}};
    constexpr float kHalfPi = 1.57079632679f;
    std::size_t idx = 0;
    for (unsigned c = 0; c < 4; ++c) {
        const float start = -kHalfPi + static_cast<float>(c) * kHalfPi; // top-right corner first
        for (unsigned i = 0; i < n; ++i) {
            const float a = start + kHalfPi * static_cast<float>(i) / static_cast<float>(n - (n > 1 ? 1 : 0));
            shape.setPoint(idx++, centers[c] + sf::Vector2f(std::cos(a), std::sin(a)) * radius);
        }
    }
    return shape;
}

void drawPanel(sf::RenderTarget& target, sf::FloatRect rect, std::optional<sf::Color> header,
               float headerHeight) {
    constexpr float kRadius = 14.f;

    sf::ConvexShape shadow = roundedRect(rect.size, kRadius);
    shadow.setPosition(rect.position + sf::Vector2f(6.f, 8.f));
    shadow.setFillColor(palette::kShadow);
    target.draw(shadow);

    sf::ConvexShape body = roundedRect(rect.size, kRadius);
    body.setPosition(rect.position);
    body.setFillColor(palette::kParchment);
    body.setOutlineThickness(5.f);
    body.setOutlineColor(palette::kWoodDark);
    target.draw(body);

    if (header) {
        sf::ConvexShape strip = roundedRect({rect.size.x - 16.f, headerHeight}, 8.f);
        strip.setPosition(rect.position + sf::Vector2f(8.f, 8.f));
        strip.setFillColor(*header);
        strip.setOutlineThickness(2.f);
        strip.setOutlineColor(palette::kGold);
        target.draw(strip);
    }

    sf::ConvexShape inlay = roundedRect(rect.size - sf::Vector2f(8.f, 8.f), kRadius - 4.f);
    inlay.setPosition(rect.position + sf::Vector2f(4.f, 4.f));
    inlay.setFillColor(sf::Color::Transparent);
    inlay.setOutlineThickness(1.5f);
    inlay.setOutlineColor(palette::kGold);
    target.draw(inlay);
}

sf::Text centeredText(const sf::Font& font, const sf::String& s, unsigned size, sf::Vector2f center,
                      sf::Color fill, float outline, sf::Color outlineColor) {
    sf::Text text(font, s, size);
    text.setFillColor(fill);
    text.setOutlineThickness(outline);
    text.setOutlineColor(outlineColor);
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({std::round(b.position.x + b.size.x / 2.f), std::round(b.position.y + b.size.y / 2.f)});
    text.setPosition({std::round(center.x), std::round(center.y)});
    return text;
}

} // namespace gui
