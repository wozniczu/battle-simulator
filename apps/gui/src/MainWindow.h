#pragma once

#include <memory>
#include <vector>

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>

#include <battlesim/Battle.h>

#include "BattleRenderer.h"
#include "Button.h"
#include "ResourceManager.h"
#include "Slider.h"

namespace gui {

/**
 * @brief Application window: army setup screen and the battle view.
 *
 * Owns the battlesim::Battle while it runs, advances it with a fixed time step
 * (Battle::kDefaultTimeStep, independent of the frame rate) and lets BattleRenderer
 * draw it. All game rules live in the engine; this class only translates input and
 * time into engine calls.
 */
class MainWindow {
public:
    /// Opens the 1400x800 window and builds the setup screen.
    explicit MainWindow(ResourceManager& resources);

    /// Runs the event/update/draw loop until the window is closed.
    void run();

private:
    enum class Screen { Setup, Battle };

    struct ArmySliders {
        Slider infantry;
        Slider archers;
        Slider cavalry;
        [[nodiscard]] battlesim::ArmyConfig config() const {
            return {infantry.value(), archers.value(), cavalry.value()};
        }
    };

    static const sf::Font& requireFont(ResourceManager& resources);
    void buildLabels();
    void handleEvent(const sf::Event& event);
    void startBattle();
    void update(float frameSeconds);
    void drawSetup();

    static constexpr float kResultDisplaySeconds = 3.f;
    static constexpr int kMaxStepsPerFrame = 5;

    ResourceManager& resources_;
    const sf::Font& font_;
    sf::RenderWindow window_;
    BattleRenderer renderer_;
    ArmySliders blue_;
    ArmySliders red_;
    Button startButton_;
    Button exitButton_;
    std::vector<sf::Text> labels_;

    Screen screen_ = Screen::Setup;
    std::unique_ptr<battlesim::Battle> battle_;
    float accumulator_ = 0.f;
    float resultTimer_ = 0.f;
};

} // namespace gui
