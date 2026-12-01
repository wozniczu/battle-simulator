#include "Button.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "Theme.h"

namespace gui {

namespace {
sf::Color lighten(sf::Color c, int amount) {
    auto up = [amount](std::uint8_t v) { return static_cast<std::uint8_t>(std::min(255, v + amount)); };
    return {up(c.r), up(c.g), up(c.b), c.a};
}
} // namespace

Button::Button(sf::Vector2f center, sf::Vector2f size, const sf::String& label, const sf::Font& font,
               Style style)
    : center_(center), size_(size), style_(style), text_(font, label, 28) {
    text_.setFillColor(palette::kGoldLight);
    text_.setOutlineThickness(2.f);
    text_.setOutlineColor(palette::kWoodDark);
    text_.setLetterSpacing(1.3f);
    const sf::FloatRect b = text_.getLocalBounds();
    text_.setOrigin({std::round(b.position.x + b.size.x / 2.f), std::round(b.position.y + b.size.y / 2.f)});
}

bool Button::contains(sf::Vector2f point) const {
    return sf::FloatRect(center_ - size_ / 2.f, size_).contains(point);
}

void Button::draw(sf::RenderTarget& target, sf::Vector2f mouse) const {
    const bool hover = contains(mouse);
    const sf::Vector2f lift = hover ? sf::Vector2f(0.f, -2.f) : sf::Vector2f(0.f, 0.f);
    const sf::Vector2f topLeft = center_ - size_ / 2.f + lift;
    const sf::Color base = style_ == Style::Primary ? palette::kWood : palette::kCrimsonButton;

    sf::ConvexShape shadow = roundedRect(size_, 12.f);
    shadow.setPosition(center_ - size_ / 2.f + sf::Vector2f(4.f, hover ? 8.f : 6.f));
    shadow.setFillColor(palette::kShadow);
    target.draw(shadow);

    sf::ConvexShape body = roundedRect(size_, 12.f);
    body.setPosition(topLeft);
    body.setFillColor(hover ? lighten(base, 28) : base);
    body.setOutlineThickness(3.f);
    body.setOutlineColor(hover ? palette::kGoldLight : palette::kGold);
    target.draw(body);

    // Upper highlight band gives the wood a slightly rounded, lacquered look.
    sf::ConvexShape shine = roundedRect({size_.x - 12.f, size_.y * 0.42f}, 8.f);
    shine.setPosition(topLeft + sf::Vector2f(6.f, 5.f));
    shine.setFillColor(sf::Color(255, 240, 200, hover ? 46 : 30));
    target.draw(shine);

    sf::ConvexShape inlay = roundedRect(size_ - sf::Vector2f(10.f, 10.f), 8.f);
    inlay.setPosition(topLeft + sf::Vector2f(5.f, 5.f));
    inlay.setFillColor(sf::Color::Transparent);
    inlay.setOutlineThickness(1.f);
    inlay.setOutlineColor(sf::Color(palette::kGold.r, palette::kGold.g, palette::kGold.b, 120));
    target.draw(inlay);

    sf::Text text = text_;
    text.setPosition({std::round(center_.x), std::round(center_.y + lift.y)});
    target.draw(text);
}

} // namespace gui
