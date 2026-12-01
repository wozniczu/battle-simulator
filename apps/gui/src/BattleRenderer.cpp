#include "BattleRenderer.h"

#include <cmath>
#include <string>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>

namespace gui {

namespace {

sf::Vector2f toSf(battlesim::Vec2 v) { return {v.x, v.y}; }

std::string unitTexturePath(battlesim::UnitType type, battlesim::Team team) {
    std::string name;
    switch (type) {
        case battlesim::UnitType::Infantry: name = "infantry"; break;
        case battlesim::UnitType::Archer: name = "archer"; break;
        case battlesim::UnitType::Cavalry: name = "cavalry"; break;
    }
    return "textures/" + name + (team == battlesim::Team::Blue ? "_blue.png" : "_red.png");
}

} // namespace

BattleRenderer::BattleRenderer(ResourceManager& resources)
    : resources_(resources), bannerFont_(resources.font("fonts/alpha_echo.ttf")) {
    if (!bannerFont_) bannerFont_ = resources.font("fonts/arial.ttf");
}

const sf::Texture& BattleRenderer::unitTexture(battlesim::UnitType type, battlesim::Team team) const {
    return resources_.texture(unitTexturePath(type, team));
}

void BattleRenderer::draw(sf::RenderTarget& target, const battlesim::Battle& battle) const {
    drawArena(target, battle.arena());
    battle.forEachUnit([&](const battlesim::Unit& u) {
        if (u.isAlive()) drawUnit(target, u);
    });
    for (const auto& arrow : battle.arrows()) drawArrow(target, arrow);
    if (battle.isFinished()) drawBanner(target, battle);
}

void BattleRenderer::drawArena(sf::RenderTarget& target, const battlesim::Arena& arena) const {
    const sf::Texture& tex = resources_.texture("textures/arena.png");
    sf::Sprite sprite(tex);
    sprite.setScale({arena.width / static_cast<float>(tex.getSize().x),
                     arena.height / static_cast<float>(tex.getSize().y)});
    target.draw(sprite);
}

void BattleRenderer::drawUnit(sf::RenderTarget& target, const battlesim::Unit& unit) const {
    const sf::Texture& tex = unitTexture(unit.type(), unit.team());
    sf::Sprite sprite(tex);
    const sf::Vector2f texSize(tex.getSize());
    // Scale the texture to the unit's footprint from the engine; mirror when facing left.
    const float scale = unit.size() / texSize.x;
    sprite.setOrigin(texSize / 2.f);
    sprite.setScale({unit.facingRight() ? scale : -scale, scale});
    sprite.setPosition(toSf(unit.position()));
    target.draw(sprite);
}

void BattleRenderer::drawArrow(sf::RenderTarget& target, const battlesim::Arrow& arrow) const {
    sf::RectangleShape shape({10.f, 2.f});
    shape.setFillColor(sf::Color::Black);
    shape.setOrigin({5.f, 1.f});
    shape.setPosition(toSf(arrow.position));
    shape.setRotation(sf::radians(std::atan2(arrow.direction.y, arrow.direction.x)));
    target.draw(shape);
}

void BattleRenderer::drawBanner(sf::RenderTarget& target, const battlesim::Battle& battle) const {
    if (!bannerFont_) return;
    sf::Text text(*bannerFont_);
    switch (battle.outcome()) {
        case battlesim::Outcome::BlueWins:
            text.setString("NIEBIESCY WYGRALI");
            text.setFillColor(sf::Color::Blue);
            break;
        case battlesim::Outcome::RedWins:
            text.setString("CZERWONI WYGRALI");
            text.setFillColor(sf::Color::Red);
            break;
        default:
            text.setString(L"Bitwa zakończona remisem!");
            text.setFillColor(sf::Color::Black);
            break;
    }
    text.setOrigin(text.getLocalBounds().getCenter());
    text.setPosition({battle.arena().width / 2.f, battle.arena().height / 2.f});
    target.draw(text);
}

} // namespace gui
