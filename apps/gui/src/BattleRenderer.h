#pragma once

#include <SFML/Graphics/RenderTarget.hpp>

#include <battlesim/Battle.h>

#include "ResourceManager.h"

namespace gui {

/**
 * @brief Draws a battlesim::Battle with SFML.
 *
 * Purely a view: it takes the battle by const reference and never changes it. All
 * textures come from the shared ResourceManager.
 */
class BattleRenderer {
public:
    /// @param resources Shared texture/font cache (must outlive the renderer).
    explicit BattleRenderer(ResourceManager& resources);

    /// Draws arena, living units, arrows and - once finished - the result banner.
    void draw(sf::RenderTarget& target, const battlesim::Battle& battle) const;

private:
    void drawArena(sf::RenderTarget& target, const battlesim::Arena& arena) const;
    void drawUnit(sf::RenderTarget& target, const battlesim::Unit& unit) const;
    void drawArrow(sf::RenderTarget& target, const battlesim::Arrow& arrow) const;
    void drawBanner(sf::RenderTarget& target, const battlesim::Battle& battle) const;
    [[nodiscard]] const sf::Texture& unitTexture(battlesim::UnitType type, battlesim::Team team) const;

    ResourceManager& resources_;
    const sf::Font* bannerFont_;
};

} // namespace gui
