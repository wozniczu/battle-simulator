#include "SetupScreen.h"

#include <cmath>
#include <string>

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>

namespace gui {

namespace {
constexpr int kMaxUnitsPerType = 50;
constexpr int kDefaultUnitsPerType = 10;
constexpr float kHeaderHeight = 56.f;
constexpr float kFirstRowY = 108.f;  // relative to the panel top
constexpr float kRowSpacing = 68.f;
constexpr float kIconSize = 54.f;

constexpr std::array<battlesim::UnitType, 3> kTypes{battlesim::UnitType::Infantry, battlesim::UnitType::Archer,
                                                  battlesim::UnitType::Cavalry};

const wchar_t* typeLabel(battlesim::UnitType t) {
    switch (t) {
        case battlesim::UnitType::Infantry: return L"Piechota";
        case battlesim::UnitType::Archer: return L"Łucznicy";
        case battlesim::UnitType::Cavalry: return L"Kawaleria";
    }
    return L"";
}

std::string unitTexture(battlesim::UnitType t, battlesim::Team team) {
    const char* name = t == battlesim::UnitType::Infantry ? "infantry"
                       : t == battlesim::UnitType::Archer ? "archer"
                                                        : "cavalry";
    return std::string("textures/") + name + (team == battlesim::Team::Blue ? "_blue.png" : "_red.png");
}
} // namespace

SetupScreen::TeamPanel SetupScreen::makePanel(battlesim::Team team, sf::FloatRect rect, const Theme& theme) {
    auto slider = [&](int row) {
        const sf::Vector2f origin{rect.position.x + 228.f,
                                  rect.position.y + kFirstRowY + static_cast<float>(row) * kRowSpacing};
        return Slider(origin, 0, kMaxUnitsPerType, kDefaultUnitsPerType, theme.ui, teamColor(team));
    };
    return TeamPanel{team, rect, {slider(0), slider(1), slider(2)}};
}

SetupScreen::SetupScreen(ResourceManager& resources, const Theme& theme, sf::Vector2f screenSize)
    : resources_(resources),
      theme_(theme),
      screenSize_(screenSize),
      panels_{makePanel(battlesim::Team::Blue, {{55.f, 150.f}, {505.f, 330.f}}, theme),
              makePanel(battlesim::Team::Red, {{screenSize.x - 560.f, 150.f}, {505.f, 330.f}}, theme)},
      startButton_({screenSize.x / 2.f, 600.f}, {280.f, 74.f}, L"DO BITWY!", theme.ui),
      exitButton_({screenSize.x / 2.f, 694.f}, {280.f, 62.f}, L"WYJDŹ", theme.ui, Button::Style::Danger) {}

battlesim::ArmyConfig SetupScreen::army(battlesim::Team team) const {
    const auto& s = panels_[team == battlesim::Team::Blue ? 0 : 1].sliders;
    return {s[0].value(), s[1].value(), s[2].value()};
}

SetupScreen::Action SetupScreen::handleEvent(const sf::Event& event) {
    for (auto& panel : panels_) {
        for (auto& s : panel.sliders) s.handleEvent(event);
    }
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button != sf::Mouse::Button::Left) return Action::None;
        const sf::Vector2f p(press->position);
        if (startButton_.contains(p)) return Action::Start;
        if (exitButton_.contains(p)) return Action::Exit;
    }
    return Action::None;
}

void SetupScreen::drawPanel(sf::RenderTarget& target, const TeamPanel& panel, sf::Vector2f mouse) const {
    const sf::FloatRect& r = panel.rect;
    gui::drawPanel(target, r, teamColor(panel.team), kHeaderHeight);

    const char* title = panel.team == battlesim::Team::Blue ? "NIEBIESCY" : "CZERWONI";
    target.draw(centeredText(theme_.title, title, 36, {r.position.x + r.size.x / 2.f, r.position.y + 8.f + kHeaderHeight / 2.f},
                             palette::kGoldLight, 2.f));

    for (std::size_t row = 0; row < kTypes.size(); ++row) {
        const float y = r.position.y + kFirstRowY + static_cast<float>(row) * kRowSpacing;

        // Unit portrait in a small round frame.
        const sf::Texture& tex = resources_.texture(unitTexture(kTypes[row], panel.team));
        sf::CircleShape frame(kIconSize / 2.f + 2.f, 32);
        frame.setOrigin({frame.getRadius(), frame.getRadius()});
        frame.setPosition({r.position.x + 52.f, y});
        frame.setFillColor(palette::kParchmentDark);
        frame.setOutlineThickness(2.f);
        frame.setOutlineColor(palette::kWood);
        target.draw(frame);
        sf::Sprite icon(tex);
        const float scale = kIconSize / static_cast<float>(tex.getSize().x);
        icon.setOrigin(sf::Vector2f(tex.getSize()) / 2.f);
        icon.setScale({panel.team == battlesim::Team::Blue ? scale : -scale, scale}); // face the enemy
        icon.setPosition({r.position.x + 52.f, y});
        target.draw(icon);

        sf::Text label(theme_.ui, typeLabel(kTypes[row]), 22);
        label.setFillColor(palette::kInk);
        const sf::FloatRect lb = label.getLocalBounds();
        label.setOrigin({0.f, std::round(lb.position.y + lb.size.y / 2.f)});
        label.setPosition({r.position.x + 92.f, std::round(y)});
        target.draw(label);

        panel.sliders[row].draw(target, mouse);
    }

    const battlesim::ArmyConfig a = army(panel.team);
    const std::wstring total = L"Razem: " + std::to_wstring(a.total());
    target.draw(centeredText(theme_.ui, total, 20, {r.position.x + r.size.x / 2.f, r.position.y + r.size.y - 30.f},
                             palette::kWood));
}

void SetupScreen::draw(sf::RenderTarget& target, sf::Vector2f mouse) const {
    const sf::Texture& bg = resources_.texture("textures/menu.png");
    sf::Sprite background(bg);
    background.setScale({screenSize_.x / static_cast<float>(bg.getSize().x),
                         screenSize_.y / static_cast<float>(bg.getSize().y)});
    target.draw(background);

    // Title plaque.
    const sf::FloatRect titleRect({screenSize_.x / 2.f - 290.f, 26.f}, {580.f, 92.f});
    gui::drawPanel(target, titleRect, palette::kWood, 76.f);
    target.draw(centeredText(theme_.title, "SYMULACJA BITWY", 50,
                             {screenSize_.x / 2.f, titleRect.position.y + 8.f + 38.f}, palette::kGoldLight, 3.f));

    for (const auto& panel : panels_) drawPanel(target, panel, mouse);
    startButton_.draw(target, mouse);
    exitButton_.draw(target, mouse);
}

} // namespace gui
