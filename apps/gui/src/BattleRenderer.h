#pragma once

#include <SFML/Graphics/RenderTarget.hpp>

#include <battlesim/Battle.h>

#include "ResourceManager.h"
#include "Theme.h"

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
    /// @param theme     Fonts of the interface (must outlive the renderer).
    BattleRenderer(ResourceManager& resources, const Theme& theme);

    /**
     * @brief Draws arena, living units with health bars, arrows, the status bar and -
     *        once finished - the result banner.
     */
    void draw(sf::RenderTarget& target, const battlesim::Battle& battle) const;

private:
    void drawArena(sf::RenderTarget& target, const battlesim::Arena& arena) const;
    void drawUnit(sf::RenderTarget& target, const battlesim::Unit& unit) const;
    static void drawHealthBar(sf::RenderTarget& target, const battlesim::Unit& unit);
    static void drawArrow(sf::RenderTarget& target, const battlesim::Arrow& arrow);
    void drawStatusBar(sf::RenderTarget& target, const battlesim::Battle& battle) const;
    void drawBanner(sf::RenderTarget& target, const battlesim::Battle& battle) const;
    [[nodiscard]] const sf::Texture& unitTexture(battlesim::UnitType type, battlesim::Team team) const;

    ResourceManager& resources_;
    const Theme& theme_;
};

} // namespace gui
