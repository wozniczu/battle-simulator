// battle_simulator - SFML front-end of the battle simulator.
//
//   battle_simulator                                interactive game
//   battle_simulator --snapshot out.png [--seconds S] [--seed N]
//                                                   render one frame off-screen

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

namespace {

/// Simulates a default 10/10/10 battle for @p seconds and saves one rendered frame.
int renderSnapshot(gui::ResourceManager& resources, const std::string& file, float seconds,
                   std::uint32_t seed) {
    battlesim::BattleConfig cfg;
    cfg.blue = {10, 10, 10};
    cfg.red = {10, 10, 10};
    cfg.seed = seed;
    battlesim::Battle battle(cfg);
    while (!battle.isFinished() && battle.elapsedTime() < static_cast<double>(seconds)) battle.step();

    const sf::Vector2u size{static_cast<unsigned>(cfg.arena.width), static_cast<unsigned>(cfg.arena.height)};
    sf::RenderTexture target(size);
    target.clear(sf::Color::White);
    gui::BattleRenderer(resources).draw(target, battle);
    target.display();
    if (!target.getTexture().copyToImage().saveToFile(file)) {
        std::cerr << "Cannot write " << file << '\n';
        return 1;
    }
    std::cout << "Saved " << file << " (t = " << battle.elapsedTime() << " s, seed " << seed << ")\n";
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    try {
        gui::ResourceManager resources(gui::ResourceManager::locateAssets(argc > 0 ? argv[0] : nullptr));

        std::string snapshot;
        float seconds = 8.f;
        std::uint32_t seed = 42;
        for (int i = 1; i + 1 < argc; i += 2) {
            const std::string arg = argv[i];
            if (arg == "--snapshot") snapshot = argv[i + 1];
            else if (arg == "--seconds") seconds = std::stof(argv[i + 1]);
            else if (arg == "--seed") seed = static_cast<std::uint32_t>(std::stoul(argv[i + 1]));
        }
        if (!snapshot.empty()) return renderSnapshot(resources, snapshot, seconds, seed);

        gui::MainWindow window(resources);
        window.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
