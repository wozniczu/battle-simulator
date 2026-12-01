#include "MainWindow.h"

#include <iostream>
#include <random>
#include <stdexcept>

#include <SFML/Graphics/Sprite.hpp>
#include <SFML/System/Clock.hpp>

namespace gui {

namespace {
constexpr unsigned kWidth = 1400;
constexpr unsigned kHeight = 800;
constexpr int kMaxUnitsPerType = 50;
constexpr int kDefaultUnitsPerType = 10;

sf::Text makeLabel(const sf::Font& font, const sf::String& s, sf::Vector2f pos, unsigned size,
                   sf::Color fill) {
    sf::Text t(font, s, size);
    t.setPosition(pos);
    t.setFillColor(fill);
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(1.f);
    return t;
}
} // namespace

const sf::Font& MainWindow::requireFont(ResourceManager& resources) {
    if (const sf::Font* f = resources.font("fonts/arial.ttf")) return *f;
    if (const sf::Font* f = resources.font("fonts/Raleway-Black.ttf")) return *f;
    throw std::runtime_error("No UI font found in assets/fonts");
}

MainWindow::MainWindow(ResourceManager& resources)
    : resources_(resources),
      font_(requireFont(resources)),
      window_(sf::VideoMode({kWidth, kHeight}), "Symulacja Wojny", sf::Style::Close),
      renderer_(resources),
      blue_{Slider({250.f, 170.f}, 0, kMaxUnitsPerType, kDefaultUnitsPerType, font_),
            Slider({250.f, 270.f}, 0, kMaxUnitsPerType, kDefaultUnitsPerType, font_),
            Slider({250.f, 370.f}, 0, kMaxUnitsPerType, kDefaultUnitsPerType, font_)},
      red_{Slider({1000.f, 170.f}, 0, kMaxUnitsPerType, kDefaultUnitsPerType, font_),
           Slider({1000.f, 270.f}, 0, kMaxUnitsPerType, kDefaultUnitsPerType, font_),
           Slider({1000.f, 370.f}, 0, kMaxUnitsPerType, kDefaultUnitsPerType, font_)},
      startButton_({700.f, 600.f}, {200.f, 80.f}, "START", font_),
      exitButton_({700.f, 700.f}, {200.f, 80.f}, L"WYJDŹ", font_) {
    window_.setFramerateLimit(60);
    buildLabels();
}

void MainWindow::buildLabels() {
    labels_.push_back(makeLabel(font_, "Niebiescy", {200.f, 50.f}, 30, sf::Color::Blue));
    labels_.push_back(makeLabel(font_, "Czerwoni", {950.f, 50.f}, 30, sf::Color::Red));
    for (float x : {100.f, 850.f}) {
        labels_.push_back(makeLabel(font_, L"Piechota:", {x, 150.f}, 24, sf::Color::White));
        labels_.push_back(makeLabel(font_, L"Łucznicy:", {x, 250.f}, 24, sf::Color::White));
        labels_.push_back(makeLabel(font_, L"Kawaleria:", {x, 350.f}, 24, sf::Color::White));
    }
}

void MainWindow::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        while (const std::optional<sf::Event> event = window_.pollEvent()) {
            handleEvent(*event);
        }
        update(clock.restart().asSeconds());

        window_.clear(sf::Color::White);
        if (screen_ == Screen::Battle && battle_) {
            renderer_.draw(window_, *battle_);
        } else {
            drawSetup();
        }
        window_.display();
    }
}

void MainWindow::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        window_.close();
        return;
    }
    if (screen_ != Screen::Setup) return;

    for (Slider* s : {&blue_.infantry, &blue_.archers, &blue_.cavalry, &red_.infantry, &red_.archers,
                      &red_.cavalry}) {
        s->handleEvent(event);
    }
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button != sf::Mouse::Button::Left) return;
        const sf::Vector2f p(press->position);
        if (startButton_.contains(p)) {
            startBattle();
        } else if (exitButton_.contains(p)) {
            window_.close();
        }
    }
}

void MainWindow::startBattle() {
    battlesim::BattleConfig config;
    config.blue = blue_.config();
    config.red = red_.config();
    config.seed = std::random_device{}();
    config.arena = {static_cast<float>(kWidth), static_cast<float>(kHeight)};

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

void MainWindow::drawSetup() {
    const sf::Texture& menu = resources_.texture("textures/menu.png");
    sf::Sprite background(menu);
    background.setScale({static_cast<float>(kWidth) / static_cast<float>(menu.getSize().x),
                         static_cast<float>(kHeight) / static_cast<float>(menu.getSize().y)});
    window_.draw(background);

    for (const auto& label : labels_) window_.draw(label);
    for (Slider* s : {&blue_.infantry, &blue_.archers, &blue_.cavalry, &red_.infantry, &red_.archers,
                      &red_.cavalry}) {
        s->draw(window_);
    }
    startButton_.draw(window_);
    exitButton_.draw(window_);
}

} // namespace gui
