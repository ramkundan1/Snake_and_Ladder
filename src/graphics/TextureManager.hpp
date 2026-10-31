#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <string>
#include <unordered_map>

// ================================================================
// TEXTURE / SOUND MANAGER
//
// Simple resource cache so multiple objects that use the same
// image or sound file (e.g. 15 promotion portals all sharing
// promotion.png) only load it from disk once.
// ================================================================

class TextureManager
{
private:
    std::unordered_map<std::string, sf::Texture> textures;
    std::unordered_map<std::string, sf::SoundBuffer> soundBuffers;

    TextureManager() = default;

public:
    static TextureManager& getInstance();

    sf::Texture& getTexture(const std::string& filename);

    sf::SoundBuffer& getSoundBuffer(const std::string& filename);
};
