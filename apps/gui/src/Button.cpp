#include "Button.h"

#include <SFML/Window/Mouse.hpp>

namespace gui {

namespace {
const sf::Color kIdle(100, 100, 100);
const sf::Color kHover(150, 150, 150);
} // namespace

Button::Button(sf::Vector2f center, sf::Vector2f size, const sf::String& label, const sf::Font& font)
    : text_(font, label, 24) {
    shape_.setSize(size);
    shape_.setOrigin(size / 2.f);
    shape_.setPosition(center);
    shape_.setFillColor(kIdle);
    shape_.setOutlineThickness(2.f);
    shape_.setOutlineColor(sf::Color::Black);

    text_.setFillColor(sf::Color::White);
    text_.setOrigin(text_.getLocalBounds().getCenter());
    text_.setPosition(center);
}

bool Button::contains(sf::Vector2f point) const { return shape_.getGlobalBounds().contains(point); }

void Button::draw(sf::RenderWindow& window) {
    const sf::Vector2f mouse(sf::Mouse::getPosition(window));
    shape_.setFillColor(contains(mouse) ? kHover : kIdle);
    window.draw(shape_);
    window.draw(text_);
}

} // namespace gui
