#include "Slider.h"

#include <algorithm>
#include <cmath>
#include <string>

#include <SFML/Graphics/CircleShape.hpp>

#include "Theme.h"

namespace gui {

Slider::Slider(sf::Vector2f origin, int min, int max, int value, const sf::Font& font, sf::Color fill)
    : origin_(origin), min_(min), max_(std::max(min + 1, max)), value_(min), fill_(fill), font_(font) {
    setValue(value);
}

void Slider::setValue(int value) { value_ = std::clamp(value, min_, max_); }

sf::Vector2f Slider::knobCenter() const {
    const float t = static_cast<float>(value_ - min_) / static_cast<float>(max_ - min_);
    return {origin_.x + t * kTrackWidth, origin_.y};
}

bool Slider::hitsControl(sf::Vector2f p) const {
    const sf::FloatRect area({origin_.x - kKnobRadius, origin_.y - kKnobRadius},
                             {kTrackWidth + 2.f * kKnobRadius, 2.f * kKnobRadius});
    return area.contains(p);
}

void Slider::dragTo(float mouseX) {
    const float t = std::clamp((mouseX - origin_.x) / kTrackWidth, 0.f, 1.f);
    setValue(min_ + static_cast<int>(std::lround(t * static_cast<float>(max_ - min_))));
}

void Slider::handleEvent(const sf::Event& event) {
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button == sf::Mouse::Button::Left && hitsControl(sf::Vector2f(press->position))) {
            dragging_ = true;
            dragTo(static_cast<float>(press->position.x));
        }
    } else if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        if (dragging_) dragTo(static_cast<float>(move->position.x));
    } else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (release->button == sf::Mouse::Button::Left) dragging_ = false;
    } else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (hitsControl(sf::Vector2f(wheel->position))) setValue(value_ + (wheel->delta > 0.f ? 1 : -1));
    }
}

void Slider::draw(sf::RenderTarget& target, sf::Vector2f mouse) const {
    const sf::Vector2f knob = knobCenter();
    const bool hot = dragging_ || hitsControl(mouse);

    // Groove.
    sf::ConvexShape groove = roundedRect({kTrackWidth, kTrackHeight}, kTrackHeight / 2.f);
    groove.setPosition({origin_.x, origin_.y - kTrackHeight / 2.f});
    groove.setFillColor(palette::kWoodDark);
    groove.setOutlineThickness(2.f);
    groove.setOutlineColor(palette::kWood);
    target.draw(groove);

    // Filled part.
    const float filled = knob.x - origin_.x;
    if (filled > 2.f) {
        sf::ConvexShape bar = roundedRect({filled, kTrackHeight - 4.f}, (kTrackHeight - 4.f) / 2.f);
        bar.setPosition({origin_.x, origin_.y - (kTrackHeight - 4.f) / 2.f});
        bar.setFillColor(fill_);
        target.draw(bar);
    }

    // Gold knob, like a coin.
    sf::CircleShape coin(kKnobRadius + (hot ? 2.f : 0.f), 24);
    coin.setOrigin({coin.getRadius(), coin.getRadius()});
    coin.setPosition(knob);
    coin.setFillColor(hot ? palette::kGoldLight : palette::kGold);
    coin.setOutlineThickness(3.f);
    coin.setOutlineColor(palette::kWoodDark);
    target.draw(coin);
    sf::CircleShape boss(4.f, 12);
    boss.setOrigin({4.f, 4.f});
    boss.setPosition(knob);
    boss.setFillColor(palette::kWood);
    target.draw(boss);

    // Value plaque.
    const sf::Vector2f plaquePos{origin_.x + kTrackWidth + 22.f, origin_.y - 17.f};
    sf::ConvexShape plaque = roundedRect({kPlaqueWidth, 34.f}, 6.f);
    plaque.setPosition(plaquePos);
    plaque.setFillColor(palette::kParchmentDark);
    plaque.setOutlineThickness(2.f);
    plaque.setOutlineColor(palette::kWood);
    target.draw(plaque);
    target.draw(centeredText(font_, std::to_string(value_), 20,
                             plaquePos + sf::Vector2f(kPlaqueWidth / 2.f, 17.f), palette::kInk));
}

} // namespace gui
