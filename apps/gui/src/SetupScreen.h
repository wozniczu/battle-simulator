#pragma once

#include <array>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>

#include <battlesim/Battle.h>

#include "Button.h"
#include "ResourceManager.h"
#include "Slider.h"
#include "Theme.h"

namespace gui {

/**
 * @brief Army selection screen: one framed panel per team with a slider for each unit
 *        type, plus START and quit buttons.
 *
 * Independent of the window, so it can also be rendered off-screen (`--snapshot`).
 */
class SetupScreen {
public:
    /// What the player asked for in handleEvent().
    enum class Action { None, Start, Exit };

    SetupScreen(ResourceManager& resources, const Theme& theme, sf::Vector2f screenSize);

    /// Forwards input to the widgets and reports button clicks.
    Action handleEvent(const sf::Event& event);
    /// Draws the whole screen; @p mouse is used for hover effects.
    void draw(sf::RenderTarget& target, sf::Vector2f mouse) const;

    /// Army sizes currently selected for @p team.
    [[nodiscard]] battlesim::ArmyConfig army(battlesim::Team team) const;

private:
    struct TeamPanel {
        battlesim::Team team;
        sf::FloatRect rect;
        std::array<Slider, 3> sliders; ///< infantry, archers, cavalry
    };

    static TeamPanel makePanel(battlesim::Team team, sf::FloatRect rect, const Theme& theme);
    void drawPanel(sf::RenderTarget& target, const TeamPanel& panel, sf::Vector2f mouse) const;

    ResourceManager& resources_;
    const Theme& theme_;
    sf::Vector2f screenSize_;
    std::array<TeamPanel, 2> panels_;
    Button startButton_;
    Button exitButton_;
};

} // namespace gui
