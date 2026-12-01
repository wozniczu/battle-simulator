#include "BattleRenderer.h"

#include <cmath>
#include <cstdio>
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

BattleRenderer::BattleRenderer(ResourceManager& resources, const Theme& theme)
    : resources_(resources), theme_(theme) {}

const sf::Texture& BattleRenderer::unitTexture(battlesim::UnitType type, battlesim::Team team) const {
    return resources_.texture(unitTexturePath(type, team));
}

void BattleRenderer::draw(sf::RenderTarget& target, const battlesim::Battle& battle) const {
    drawArena(target, battle.arena());
    battle.forEachUnit([&](const battlesim::Unit& u) {
        if (u.isAlive()) drawUnit(target, u);
    });
    for (const auto& arrow : battle.arrows()) drawArrow(target, arrow);
    battle.forEachUnit([&](const battlesim::Unit& u) {
        if (u.isAlive()) drawHealthBar(target, u);
    });
    drawStatusBar(target, battle);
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

void BattleRenderer::drawHealthBar(sf::RenderTarget& target, const battlesim::Unit& unit) {
    const float ratio = unit.health() / unit.maxHealth();
    if (ratio >= 1.f) return; // only wounded units show a bar, to keep the field readable

    constexpr float kWidth = 26.f;
    constexpr float kHeight = 4.f;
    const sf::Vector2f pos = toSf(unit.position()) + sf::Vector2f(-kWidth / 2.f, -unit.size() / 2.f - 2.f);

    sf::RectangleShape back({kWidth, kHeight});
    back.setPosition(pos);
    back.setFillColor(sf::Color(30, 18, 10, 200));
    back.setOutlineThickness(1.f);
    back.setOutlineColor(sf::Color(30, 18, 10, 200));
    target.draw(back);

    sf::RectangleShape fill({kWidth * ratio, kHeight});
    fill.setPosition(pos);
    fill.setFillColor(ratio > 0.5f ? sf::Color(96, 186, 70) : ratio > 0.25f ? sf::Color(226, 178, 48)
                                                                             : sf::Color(206, 58, 44));
    target.draw(fill);
}

void BattleRenderer::drawArrow(sf::RenderTarget& target, const battlesim::Arrow& arrow) {
    sf::RectangleShape shape({12.f, 2.f});
    shape.setFillColor(sf::Color(40, 26, 14));
    shape.setOrigin({6.f, 1.f});
    shape.setPosition(toSf(arrow.position));
    shape.setRotation(sf::radians(std::atan2(arrow.direction.y, arrow.direction.x)));
    target.draw(shape);
}

void BattleRenderer::drawStatusBar(sf::RenderTarget& target, const battlesim::Battle& battle) const {
    const float cx = battle.arena().width / 2.f;
    const sf::FloatRect rect({cx - 320.f, 12.f}, {640.f, 56.f});
    drawPanel(target, rect);

    const float cy = rect.position.y + rect.size.y / 2.f;

    // Team names are pinned to the panel edges and each count sits centred in its own
    // fixed slot, so nothing shifts when the numbers change width (150 -> 9).
    auto pinned = [&](const char* name, sf::Color color, bool alignLeft) {
        sf::Text text(theme_.title, name, 26);
        text.setFillColor(color);
        const sf::FloatRect b = text.getLocalBounds();
        const float originX = alignLeft ? b.position.x : b.position.x + b.size.x;
        text.setOrigin({std::round(originX), std::round(b.position.y + b.size.y / 2.f)});
        text.setPosition({std::round(alignLeft ? rect.position.x + 22.f : rect.position.x + rect.size.x - 22.f),
                          std::round(cy)});
        target.draw(text);
    };
    pinned("NIEBIESCY", palette::kBlue, true);
    pinned("CZERWONI", palette::kRed, false);

    constexpr float kCountSlotOffset = 95.f;  // distance of each count's centre from the clock
    target.draw(centeredText(theme_.title, std::to_string(battle.aliveCount(battlesim::Team::Blue)), 28,
                             {cx - kCountSlotOffset, cy}, palette::kBlue));
    target.draw(centeredText(theme_.title, std::to_string(battle.aliveCount(battlesim::Team::Red)), 28,
                             {cx + kCountSlotOffset, cy}, palette::kRed));

    const int seconds = static_cast<int>(battle.elapsedTime());
    char clock[16];
    std::snprintf(clock, sizeof clock, "%d:%02d", seconds / 60, seconds % 60);
    target.draw(centeredText(theme_.ui, clock, 22, {cx, cy}, palette::kInk));
}

void BattleRenderer::drawBanner(sf::RenderTarget& target, const battlesim::Battle& battle) const {
    const sf::Vector2f center{battle.arena().width / 2.f, battle.arena().height / 2.f};

    sf::RectangleShape dim(sf::Vector2f(battle.arena().width, battle.arena().height));
    dim.setFillColor(sf::Color(0, 0, 0, 90));
    target.draw(dim);

    sf::Color color = palette::kWood;
    std::string title = "REMIS";
    switch (battle.outcome()) {
        case battlesim::Outcome::BlueWins:
            color = palette::kBlue;
            title = "NIEBIESCY WYGRALI";
            break;
        case battlesim::Outcome::RedWins:
            color = palette::kRed;
            title = "CZERWONI WYGRALI";
            break;
        default: break;
    }

    const sf::FloatRect rect(center - sf::Vector2f(340.f, 90.f), {680.f, 180.f});
    drawPanel(target, rect, color, 96.f);
    target.draw(centeredText(theme_.title, title, 54, {center.x, rect.position.y + 8.f + 48.f},
                             palette::kGoldLight, 3.f));

    const int seconds = static_cast<int>(battle.elapsedTime());
    const std::wstring sub = L"Czas bitwy: " + std::to_wstring(seconds) + L" s   •   ocalało: " +
                             std::to_wstring(battle.aliveCount(battlesim::Team::Blue) +
                                             battle.aliveCount(battlesim::Team::Red));
    target.draw(centeredText(theme_.ui, sub, 20, {center.x, rect.position.y + rect.size.y - 38.f}, palette::kInk));
}

} // namespace gui
