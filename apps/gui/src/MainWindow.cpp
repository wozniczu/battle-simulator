#include "MainWindow.h"

#include <iostream>
#include <random>

#include <SFML/Graphics/Image.hpp>
#include <SFML/System/Clock.hpp>

namespace gui {

MainWindow::MainWindow(ResourceManager& resources)
    : resources_(resources),
      theme_(Theme::load(resources)),
      window_(sf::VideoMode({kWidth, kHeight}), L"Symulacja bitwy", sf::Style::Titlebar | sf::Style::Close),
      renderer_(resources, theme_),
      setup_(resources, theme_, {static_cast<float>(kWidth), static_cast<float>(kHeight)}) {
    window_.setFramerateLimit(60);
    sf::Image icon;
    if (icon.loadFromFile(resources.pathOf("textures/icon.png"))) {
        window_.setIcon(icon);
    }
}

void MainWindow::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        while (const std::optional<sf::Event> event = window_.pollEvent()) {
            handleEvent(*event);
        }
        update(clock.restart().asSeconds());

        window_.clear(sf::Color::Black);
        if (screen_ == Screen::Battle && battle_) {
            renderer_.draw(window_, *battle_);
        } else {
            setup_.draw(window_, window_.mapPixelToCoords(sf::Mouse::getPosition(window_)));
        }
        window_.display();
    }
}

void MainWindow::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        window_.close();
        return;
    }
    if (screen_ == Screen::Battle) {
        // Escape (or a click on the result banner) returns to the menu.
        const auto* key = event.getIf<sf::Event::KeyPressed>();
        const bool escape = key && key->code == sf::Keyboard::Key::Escape;
        const bool clickAfterEnd = event.is<sf::Event::MouseButtonPressed>() && battle_ && battle_->isFinished();
        if (escape || clickAfterEnd) {
            battle_.reset();
            screen_ = Screen::Setup;
        }
        return;
    }

    switch (setup_.handleEvent(event)) {
        case SetupScreen::Action::Start: startBattle(); break;
        case SetupScreen::Action::Exit: window_.close(); break;
        case SetupScreen::Action::None: break;
    }
}

void MainWindow::startBattle() {
    battlesim::BattleConfig config;
    config.blue = setup_.army(battlesim::Team::Blue);
    config.red = setup_.army(battlesim::Team::Red);
    config.seed = std::random_device{}();
    config.arena = {static_cast<float>(kWidth), static_cast<float>(kHeight)};

    // Visible when started from a terminal; lets the battle be replayed in battle_cli.
    std::cout << "Battle seed " << config.seed << " (replay: battle_cli --seed " << config.seed
              << " --blue " << config.blue.infantry << ',' << config.blue.archers << ','
              << config.blue.cavalry << " --red " << config.red.infantry << ',' << config.red.archers
              << ',' << config.red.cavalry << ")\n";

    battle_ = std::make_unique<battlesim::Battle>(config);
    accumulator_ = 0.f;
    resultTimer_ = 0.f;
    screen_ = Screen::Battle;
}

void MainWindow::update(float frameSeconds) {
    if (screen_ != Screen::Battle || !battle_) return;

    if (battle_->isFinished()) {
        resultTimer_ += frameSeconds;
        if (resultTimer_ >= kResultDisplaySeconds) {
            battle_.reset();
            screen_ = Screen::Setup;
        }
        return;
    }

    // Fixed time step: the simulation advances in equal steps regardless of frame rate.
    constexpr float step = battlesim::Battle::kDefaultTimeStep;
    accumulator_ += frameSeconds;
    int steps = 0;
    while (accumulator_ >= step && steps < kMaxStepsPerFrame) {
        battle_->step(step);
        accumulator_ -= step;
        ++steps;
    }
    if (steps == kMaxStepsPerFrame) accumulator_ = 0.f; // drop time instead of spiralling
}

} // namespace gui
