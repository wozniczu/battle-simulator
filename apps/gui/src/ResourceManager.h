#pragma once

#include <filesystem>
#include <map>
#include <string>

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace gui {

/**
 * @brief Loads every texture and font once and hands out references to the cached
 *        objects.
 *
 * In the original code each unit loaded its own copy of its texture; now all units of
 * one kind share a single sf::Texture. Missing textures are replaced by a flat-colour
 * placeholder so the game still runs without assets.
 */
class ResourceManager {
public:
    /// @param assetsRoot Directory containing `textures/` and `fonts/`.
    explicit ResourceManager(std::filesystem::path assetsRoot);

    /**
     * @brief Finds the assets directory: next to the executable, in the working
     *        directory, or at the compile-time source location.
     * @param argv0 `argv[0]` of the program (may be empty).
     */
    static std::filesystem::path locateAssets(const char* argv0);

    /// Full path of an asset, e.g. for files loaded outside the cache (window icon).
    [[nodiscard]] std::filesystem::path pathOf(const std::string& relativePath) const {
        return root_ / relativePath;
    }

    /// Texture at `<root>/<relativePath>`, loaded on first use.
    const sf::Texture& texture(const std::string& relativePath);

    /**
     * @brief Font at `<root>/<relativePath>`, loaded on first use.
     * @return nullptr if the font cannot be opened (callers skip text then).
     */
    const sf::Font* font(const std::string& relativePath);

private:
    std::filesystem::path root_;
    std::map<std::string, sf::Texture> textures_; // std::map: references stay valid
    std::map<std::string, sf::Font> fonts_;
};

} // namespace gui
