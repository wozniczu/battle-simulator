#pragma once

#include <memory>

#include <SFML/Graphics/RenderWindow.hpp>

#include <battlesim/Battle.h>

#include "BattleRenderer.h"
#include "ResourceManager.h"
#include "SetupScreen.h"
#include "Theme.h"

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
    static constexpr unsigned kWidth = 1400;  ///< Window width in pixels
    static constexpr unsigned kHeight = 800;  ///< Window height in pixels

    /// Opens the window (title, icon) and builds the setup screen.
    explicit MainWindow(ResourceManager& resources);

    /// Runs the event/update/draw loop until the window is closed.
    void run();

private:
    enum class Screen { Setup, Battle };

    void handleEvent(const sf::Event& event);
    void startBattle();
    void update(float frameSeconds);

    static constexpr float kResultDisplaySeconds = 4.f;
    static constexpr int kMaxStepsPerFrame = 5;

    ResourceManager& resources_;
    Theme theme_;
    sf::RenderWindow window_;
    BattleRenderer renderer_;
    SetupScreen setup_;

    Screen screen_ = Screen::Setup;
    std::unique_ptr<battlesim::Battle> battle_;
    float accumulator_ = 0.f;
    float resultTimer_ = 0.f;
};

} // namespace gui
