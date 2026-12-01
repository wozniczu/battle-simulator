#include "Slider.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace gui {

Slider::Slider(sf::Vector2f origin, int min, int max, int value, const sf::Font& font)
    : origin_(origin), min_(min), max_(std::max(min + 1, max)), value_(min), label_(font) {
    axis_.setSize({kAxisWidth, kAxisHeight});
    axis_.setOrigin({0.f, kAxisHeight / 2.f});
    axis_.setPosition(origin_);
    axis_.setFillColor(sf::Color(63, 63, 63));

    knob_.setSize({kKnobWidth, kKnobHeight});
    knob_.setOrigin({kKnobWidth / 2.f, kKnobHeight / 2.f});
    knob_.setFillColor(sf::Color(192, 192, 192));

    label_.setFillColor(sf::Color::White);
    label_.setOutlineColor(sf::Color::Black);
    label_.setOutlineThickness(1.f);

    setValue(value);
}

void Slider::setValue(int value) {
    value_ = std::clamp(value, min_, max_);
    const float t = static_cast<float>(value_ - min_) / static_cast<float>(max_ - min_);
    knob_.setPosition({origin_.x + t * kAxisWidth, origin_.y});
}

void Slider::dragTo(float mouseX) {
    const float t = std::clamp((mouseX - origin_.x) / kAxisWidth, 0.f, 1.f);
    setValue(min_ + static_cast<int>(std::lround(t * static_cast<float>(max_ - min_))));
}

void Slider::handleEvent(const sf::Event& event) {
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button != sf::Mouse::Button::Left) return;
        const sf::Vector2f p(press->position);
        const bool onKnob = knob_.getGlobalBounds().contains(p);
        const bool onAxis = axis_.getGlobalBounds().contains(p);
        if (onKnob || onAxis) {
            dragging_ = true;
            dragTo(p.x);
        }
    } else if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        if (dragging_) dragTo(static_cast<float>(move->position.x));
    } else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (release->button == sf::Mouse::Button::Left) dragging_ = false;
    }
}

void Slider::drawLabel(sf::RenderWindow& window, const sf::String& s, sf::Vector2f pos, unsigned size) {
    label_.setString(s);
    label_.setCharacterSize(size);
    label_.setPosition(pos);
    window.draw(label_);
}

void Slider::draw(sf::RenderWindow& window) {
    window.draw(axis_);
    window.draw(knob_);
    drawLabel(window, std::to_string(min_), {origin_.x - 10.f, origin_.y + 5.f}, 20);
    drawLabel(window, std::to_string(max_), {origin_.x + kAxisWidth - 10.f, origin_.y + 5.f}, 20);
    drawLabel(window, std::to_string(value_),
              {knob_.getPosition().x - kKnobWidth, knob_.getPosition().y - kKnobHeight}, 15);
}

} // namespace gui
