// battle_simulator - SFML front-end of the battle simulator.
//
//   battle_simulator                                    interactive game
//   battle_simulator --snapshot out.png [--screen battle|menu] [--seconds S] [--seed N]
//                                                       render one frame off-screen

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderTexture.hpp>

#include <battlesim/Battle.h>

#include "BattleRenderer.h"
#include "MainWindow.h"
#include "ResourceManager.h"
#include "SetupScreen.h"
#include "Theme.h"

namespace {

struct SnapshotOptions {
    std::string file;
    std::string screen = "battle";
    float seconds = 8.f;
    std::uint32_t seed = 42;
};

/// Renders the menu, or a default 10/10/10 battle after @p seconds, into a PNG file.
int renderSnapshot(gui::ResourceManager& resources, const SnapshotOptions& o) {
    const gui::Theme theme = gui::Theme::load(resources);
    const sf::Vector2f size{static_cast<float>(gui::MainWindow::kWidth),
                            static_cast<float>(gui::MainWindow::kHeight)};
    sf::RenderTexture target{sf::Vector2u(size)};
    target.clear(sf::Color::Black);

    if (o.screen == "menu") {
        gui::SetupScreen(resources, theme, size).draw(target, {-1.f, -1.f});
    } else {
        battlesim::BattleConfig cfg;
        cfg.blue = {10, 10, 10};
        cfg.red = {10, 10, 10};
        cfg.seed = o.seed;
        cfg.arena = {size.x, size.y};
        battlesim::Battle battle(cfg);
        while (!battle.isFinished() && battle.elapsedTime() < static_cast<double>(o.seconds)) battle.step();
        gui::BattleRenderer(resources, theme).draw(target, battle);
    }

    target.display();
    if (!target.getTexture().copyToImage().saveToFile(o.file)) {
        std::cerr << "Cannot write " << o.file << '\n';
        return 1;
    }
    std::cout << "Saved " << o.file << '\n';
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    try {
        gui::ResourceManager resources(gui::ResourceManager::locateAssets(argc > 0 ? argv[0] : nullptr));

        SnapshotOptions snap;
        for (int i = 1; i + 1 < argc; i += 2) {
            const std::string arg = argv[i];
            if (arg == "--snapshot") snap.file = argv[i + 1];
            else if (arg == "--screen") snap.screen = argv[i + 1];
            else if (arg == "--seconds") snap.seconds = std::stof(argv[i + 1]);
            else if (arg == "--seed") snap.seed = static_cast<std::uint32_t>(std::stoul(argv[i + 1]));
        }
        if (!snap.file.empty()) return renderSnapshot(resources, snap);

        gui::MainWindow window(resources);
        window.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
