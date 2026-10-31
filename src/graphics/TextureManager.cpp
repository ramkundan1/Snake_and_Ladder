#include "TextureManager.hpp"

#include <iostream>

TextureManager& TextureManager::getInstance()
{
    static TextureManager instance;
    return instance;
}


// ================================================================
// TEXTURE
// ================================================================

sf::Texture& TextureManager::getTexture(const std::string& filename)
{
    auto it = textures.find(filename);

    if (it != textures.end())
        return it->second;

    sf::Texture texture;

    auto result = texture.loadFromFile(filename);

    if (!result)
    {
        std::cerr
            << "ERROR: Failed to load texture: "
            << filename
            << std::endl;
    }

    auto inserted =
        textures.emplace(filename, std::move(texture));

    return inserted.first->second;
}


// ================================================================
// SOUND BUFFER
// ================================================================

sf::SoundBuffer& TextureManager::getSoundBuffer(const std::string& filename)
{
    auto it = soundBuffers.find(filename);

    if (it != soundBuffers.end())
        return it->second;

    sf::SoundBuffer buffer;

    auto result = buffer.loadFromFile(filename);

    if (!result)
    {
        std::cerr
            << "ERROR: Failed to load sound: "
            << filename
            << std::endl;
    }

    auto inserted =
        soundBuffers.emplace(filename, std::move(buffer));

    return inserted.first->second;
}
