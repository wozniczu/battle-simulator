#include "ResourceManager.h"

#include <iostream>
#include <utility>

#include <SFML/Graphics/Image.hpp>

namespace gui {

ResourceManager::ResourceManager(std::filesystem::path assetsRoot) : root_(std::move(assetsRoot)) {}

std::filesystem::path ResourceManager::locateAssets(const char* argv0) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (argv0 && *argv0) {
        const fs::path nextToExe = fs::absolute(fs::path(argv0), ec).parent_path() / "assets";
        if (!ec && fs::is_directory(nextToExe, ec)) return nextToExe;
    }
    const fs::path inCwd = fs::current_path(ec) / "assets";
    if (!ec && fs::is_directory(inCwd, ec)) return inCwd;
#ifdef BATTLESIM_ASSETS_DIR
    return fs::path(BATTLESIM_ASSETS_DIR);
#else
    return inCwd;
#endif
}

const sf::Texture& ResourceManager::texture(const std::string& relativePath) {
    if (auto it = textures_.find(relativePath); it != textures_.end()) return it->second;

    sf::Texture tex;
    const auto path = root_ / relativePath;
    if (!tex.loadFromFile(path)) {
        std::cerr << "Missing texture " << path.string() << ", using a placeholder\n";
        sf::Image placeholder({64u, 64u}, sf::Color(200, 0, 200));
        (void)tex.loadFromImage(placeholder);
    }
    tex.setSmooth(true);
    return textures_.emplace(relativePath, std::move(tex)).first->second;
}

const sf::Font* ResourceManager::font(const std::string& relativePath) {
    if (auto it = fonts_.find(relativePath); it != fonts_.end()) return &it->second;

    sf::Font f;
    const auto path = root_ / relativePath;
    if (!f.openFromFile(path)) {
        std::cerr << "Missing font " << path.string() << '\n';
        return nullptr;
    }
    return &fonts_.emplace(relativePath, std::move(f)).first->second;
}

} // namespace gui
